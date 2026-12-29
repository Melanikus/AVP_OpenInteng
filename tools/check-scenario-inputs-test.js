// check-scenario-inputs-test.js: the test of tools/check-scenario-inputs.js (issue #203). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// It makes its own little inputs folder, game folder, scenarios and list in a new temporary folder, and runs the checker on them as a person would (the command line): no game data is needed and
// nothing outside the temporary folder is touched. RED FIRST: the first rows are the ones the issue asks for: a scenario that names a file with no row FAILS the "rows" check, in words, and the
// same scenario with its row passes; a copy with ONE BYTE CHANGED is REFUSED by "files", in words; "restore" puts a lost file back and never writes over one that is there.
// Gives back 0 when every check held.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const crypto = require('crypto');
const childProcess = require('child_process');

const tool = path.join(__dirname, 'check-scenario-inputs.js');
let failed = 0;

function Check(good, what) {
	console.log('  ' + (good ? 'ok' : 'FAILED') + '  ' + what);
	failed += good ? 0 : 1;
}

const sha = (buffer) => crypto.createHash('sha256').update(buffer).digest('hex');
const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'scenario-inputs-test-')).replace(/\\/g, '/');
const inputs = temp + '/inputs';
const game = temp + '/game';
// THE TWO KINDS OF CASE. A scenario names its files by DRIVE paths (C:/...): that is how every real scenario is written, and it is the only spelling "rows" reads out of a scenario's text. So the
// "rows" cases (they read text only and never open a root) write drive-style root words, on every system: textInputs and textGame, and "rows" is given the same words. The "files" and
// "restore" cases open real folders: they use the temporary folders above, which are drive paths on Windows and /tmp/... on Linux (CheckedPath takes both).
const textInputs = 'C:/Scenario-inputs-test/inputs';
const textGame = 'C:/Scenario-inputs-test/game';
const onWindows = process.platform === 'win32';
// an "absent" path is a drive path by the list's own rule: a real folder of that kind can be made only where there is a drive
const absentPath = onWindows ? temp + '/Nowhere-test' : 'C:/Scenario-inputs-test/Nowhere-test';
const scenarios = temp + '/scenarios';
const listFile = temp + '/list.txt';

for (const folder of [inputs, game, scenarios]) {
	fs.mkdirSync(folder, { recursive: true });
}

function Run(command, extra) {
	const args = [tool, command, '--inputs-root', command === 'rows' ? textInputs : inputs, '--game-root', command === 'rows' ? textGame : game, '--list', listFile, '--scenarios', scenarios].concat(extra || []);
	const result = childProcess.spawnSync(process.execPath, args, { encoding: 'utf8' });

	return { code: result.status, text: (result.stdout || '') + (result.stderr || '') };
}

function Row(name, hash, extra) {
	return 'input: ' + name + '\nwhat: a test level\nkind: kept\n' + (extra && extra.tree ? 'tree-sha256: ' : 'sha256: ') + hash + '\nfrom: made by this test\n' + ((extra && extra.lines) || '') + '\n';
}

// the files of the test
const levelBytes = Buffer.from('LEVEL-ONE-0123456789');
const otherBytes = Buffer.from('LEVEL-TWO-abcdefghij');
fs.mkdirSync(inputs + '/maps', { recursive: true });
fs.mkdirSync(inputs + '/pack/sub', { recursive: true });
fs.writeFileSync(inputs + '/maps/one.rif', levelBytes);
fs.writeFileSync(inputs + '/pack/a.txt', 'aaa');
fs.writeFileSync(inputs + '/pack/sub/b.txt', 'bbb');
fs.mkdirSync(game + '/avp_rifs', { recursive: true });
fs.writeFileSync(game + '/avp_rifs/One.RIF', levelBytes);
fs.writeFileSync(scenarios + '/acceptance-one.txt', '# a scene\nlevel ' + textInputs + '/maps/one.rif\nstart-args ' + textInputs + '/maps/one.rif\nverify ' + textInputs + '/tools/verify_x.exe ' + textInputs + '/maps/one.rif {copy}\n');

// ---- (1) RED FIRST: a scenario that names a file with no row fails, in words
fs.writeFileSync(listFile, '# an empty list\n');
let r = Run('rows');
Check(r.code === 1 && r.text.includes('acceptance-one.txt:2') && r.text.includes('inputs:maps/one.rif') && r.text.includes('the list has no row for it'), '(1) a scenario naming a file with no row FAILS "rows", in words: file, line, name (' + r.text.split('\n')[0] + ')');
Check(!r.text.includes('verify_x.exe'), '(1) a program (*.exe) a scenario names is not an input');

// the same scenario with its row passes
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)));
r = Run('rows');
Check(r.code === 0 && r.text.includes('every outside file a scenario names has a row'), '(1) the same scenario with its row passes "rows"');

// a second scenario with a new, unlisted file: red again, and only that one
fs.writeFileSync(scenarios + '/acceptance-two.txt', 'level ' + textInputs + '/maps/two.rif\n');
r = Run('rows');
Check(r.code === 1 && r.text.includes('acceptance-two.txt:1') && r.text.includes('inputs:maps/two.rif') && !r.text.includes('acceptance-one.txt'), '(1) a new scenario with a new unlisted file fails, and names only that one');
fs.unlinkSync(scenarios + '/acceptance-two.txt');

// spellings: case and slashes do not make a second name
fs.writeFileSync(scenarios + '/acceptance-case.txt', 'level ' + (textInputs + '/Maps/ONE.rif').replace(/\//g, '\\') + '\n');
r = Run('rows');
Check(r.code === 0, '(1) the same file spelled with other capitals and backslashes is the same row');
fs.unlinkSync(scenarios + '/acceptance-case.txt');

// ---- (2) HOSTILE TEXT: a path with .., a path outside both roots, placeholders, quotes, #ini values
fs.writeFileSync(scenarios + '/acceptance-dots.txt', 'level ' + textInputs + '/maps/../../secret.rif\n');
r = Run('rows');
Check(r.code === 1 && r.text.includes('has ".." in it'), '(2) a path with ".." is refused in words');
fs.unlinkSync(scenarios + '/acceptance-dots.txt');

fs.writeFileSync(scenarios + '/acceptance-out.txt', 'level C:/somewhere/else/x.rif\nstart-args D:\\other\\y.rif\n');
r = Run('rows');
Check(r.code === 1 && r.text.includes('in neither the inputs folder nor the game\'s folder') && r.text.includes('x.rif') && r.text.includes('y.rif'), '(2) a path in neither root is refused in words (a drive other than C too)');
fs.unlinkSync(scenarios + '/acceptance-out.txt');

fs.writeFileSync(scenarios + '/acceptance-holder.txt', 'make-level node {scenariodir}x.js ' + textInputs + '/made/{name}.rif\nlevel {datadir}/a.rif\n');
r = Run('rows');
Check(r.code === 0, '(2) a path with a {placeholder} is made for each run, and is not an input');
fs.unlinkSync(scenarios + '/acceptance-holder.txt');

fs.writeFileSync(scenarios + '/acceptance-quoted.txt', 'make-level cmd /c x.cmd "' + textGame + '/Some Folder"\n#ini IntengTools=' + textGame + '/Tools\n# a comment naming ' + textInputs + '/nothing.rif\n');
r = Run('rows');
Check(r.code === 1 && r.text.includes('game:Some Folder') && r.text.includes('game:Tools') && !r.text.includes('nothing.rif'), '(2) a quoted path with a space and an #ini value are read; a comment is not');
fs.unlinkSync(scenarios + '/acceptance-quoted.txt');

fs.writeFileSync(scenarios + '/acceptance-evil.txt', 'level ' + textInputs + '/maps/\u001b[31mred.rif\nlevel ' + textInputs + '/con.rif\nlevel ' + textInputs + '/maps/x\n');
r = Run('rows');
Check(r.code === 1 && !r.text.includes('\u001b'), '(2) a control character in a hostile path never reaches the screen');
Check(r.text.includes('con.rif') && r.text.includes('does not take'), '(2) a device name (con) is refused in words');
fs.unlinkSync(scenarios + '/acceptance-evil.txt');

// an "absent" folder is allowed by name, and "files" refuses it when it is there
fs.writeFileSync(scenarios + '/acceptance-nowhere.txt', '#ini IntengTools=' + absentPath + '\n');
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)) + 'absent: ' + absentPath + '\nwhy: a settings value naming a folder that is not there, on purpose\n');
r = Run('rows');
Check(r.code === 0, '(2) a folder the list names as absent on purpose is allowed in a scenario');
if (onWindows) {
	fs.mkdirSync(temp + '/Nowhere-test');
	r = Run('files');
	Check(r.code === 1 && r.text.includes('the scenarios mean it NOT to be'), '(2) "files" refuses an absent folder that is there');
} else {
	console.log('  skipped  (2) "files" refuses an absent folder that is there: an absent path is a drive path (C:/...) and this system has no drive to make one on');
}
fs.rmSync(temp + '/Nowhere-test', { recursive: true, force: true });   // only made on Windows (above); nothing to remove elsewhere
fs.unlinkSync(scenarios + '/acceptance-nowhere.txt');

// ---- (3) THE LIST ITSELF is hostile text too
const badLists = [
	['a name with ..', Row('inputs:maps/../one.rif', sha(levelBytes))],
	['a name that is a full path', Row('C:/maps/one.rif', sha(levelBytes))],
	['a backslash', Row('inputs:maps\\one.rif', sha(levelBytes))],
	['a short hash', Row('inputs:maps/one.rif', 'abcd')],
	['a row twice', Row('inputs:maps/one.rif', sha(levelBytes)) + Row('inputs:MAPS/one.rif', sha(levelBytes))],
	['a kind that is not one', Row('inputs:maps/one.rif', sha(levelBytes)).replace('kind: kept', 'kind: whatever')],
	['no "from"', Row('inputs:maps/one.rif', sha(levelBytes)).replace('from: made by this test\n', '')],
	['a remake with no words', Row('inputs:maps/one.rif', sha(levelBytes)).replace('kind: kept', 'kind: remade')],
	['a key that is not one', Row('inputs:maps/one.rif', sha(levelBytes), { lines: 'colour: red\n' })],
	['both hashes', Row('inputs:maps/one.rif', sha(levelBytes), { lines: 'tree-sha256: ' + sha(levelBytes) + '\n' })],
];

for (const [what, text] of badLists) {
	fs.writeFileSync(listFile, text);
	r = Run('rows');
	Check(r.code === 1 && r.text.includes('LIST'), '(3) a list with ' + what + ' is refused in words (' + (r.text.split('\n')[0] || '').slice(0, 90) + ')');
}

// ---- (4) THE FILES: the right bytes pass, ONE BYTE CHANGED is REFUSED
const treeText = (a, b) => sha(Buffer.from('aaa')) + '  3  a.txt\n' + sha(Buffer.from('bbb')) + '  3  sub/b.txt\n';
const treeHash = sha(Buffer.from(treeText()));
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)) + Row('inputs:pack', treeHash, { tree: true }) + Row('game:avp_rifs/One.RIF', sha(levelBytes)));
r = Run('files');
Check(r.code === 0 && r.text.includes('3 of 3 rows are as the list says'), '(4) the right file, the right folder (its tree hash) and the right game file pass "files"');

const changed = Buffer.from(levelBytes);
changed[7] ^= 0x01;   // ONE bit of one byte
fs.writeFileSync(inputs + '/maps/one.rif', changed);
r = Run('files');
Check(r.code === 1 && r.text.includes('REFUSED inputs:maps/one.rif') && r.text.includes('the list says ' + sha(levelBytes)) && r.text.includes('its sha256 is ' + sha(changed)), '(4) a copy with ONE BYTE CHANGED is REFUSED, in words, with both hashes');
Check(fs.readFileSync(inputs + '/maps/one.rif').equals(changed), '(4) the refused file is left as it was (nothing was changed or deleted)');
fs.writeFileSync(inputs + '/maps/one.rif', levelBytes);

fs.writeFileSync(inputs + '/pack/sub/b.txt', 'bbc');
r = Run('files');
Check(r.code === 1 && r.text.includes('REFUSED inputs:pack') && r.text.includes('tree-sha256'), '(4) a folder with one file changed inside it is REFUSED');
fs.writeFileSync(inputs + '/pack/sub/b.txt', 'bbb');

fs.writeFileSync(inputs + '/pack/extra.txt', 'x');
r = Run('files');
Check(r.code === 1 && r.text.includes('REFUSED inputs:pack'), '(4) a folder with one file more is REFUSED');
fs.unlinkSync(inputs + '/pack/extra.txt');

fs.unlinkSync(inputs + '/maps/one.rif');
r = Run('files');
Check(r.code === 1 && r.text.includes('MISSING inputs:maps/one.rif') && r.text.includes('It comes from: made by this test'), '(4) a missing file is reported, in words, with what it is and where it comes from');

// ---- (5) A LINK is never followed (when this machine lets the test make one)
let linked = false;

try {
	fs.mkdirSync(temp + '/elsewhere');
	fs.writeFileSync(temp + '/elsewhere/one.rif', levelBytes);
	fs.symlinkSync(temp + '/elsewhere', inputs + '/maps-link', 'junction');
	linked = true;
} catch (e) {
	console.log('  (the machine does not let this test make a link: the link rows are not run)');
}

if (linked) {
	fs.writeFileSync(listFile, Row('inputs:maps-link/one.rif', sha(levelBytes)));
	r = Run('files');
	Check(r.code === 1 && r.text.includes('is a link'), '(5) a file reached through a link is REFUSED, never read');
	fs.rmSync(inputs + '/maps-link', { force: true });   // a link is removed as a link (rmdirSync of one is ENOTDIR on Linux)
}

// ---- (6) RESTORE: a lost file is put back from a source whose hash is the row's, never from another, never over a file that is there
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes), { lines: 'copy-from: game:avp_rifs/One.RIF\n' }));
fs.writeFileSync(game + '/avp_rifs/One.RIF', otherBytes);   // the source is NOT the file the row is
r = Run('restore');
Check(r.code === 1 && r.text.includes('no source in copy-from') && !fs.existsSync(inputs + '/maps/one.rif'), '(6) a source whose hash is not the row\'s is never used');
fs.writeFileSync(game + '/avp_rifs/One.RIF', levelBytes);
r = Run('restore');
Check(r.code === 0 && fs.existsSync(inputs + '/maps/one.rif') && fs.readFileSync(inputs + '/maps/one.rif').equals(levelBytes), '(6) a source with the row\'s hash puts the file back');
r = Run('files');
Check(r.code === 0, '(6) and "files" passes on it');
fs.writeFileSync(inputs + '/maps/one.rif', changed);
r = Run('restore');
Check(r.code === 1 && fs.readFileSync(inputs + '/maps/one.rif').equals(changed), '(6) restore never writes over a file that is there, even a wrong one: it says so');

// a folder row restored from a folder with the same tree hash
fs.writeFileSync(inputs + '/maps/one.rif', levelBytes);
fs.mkdirSync(game + '/pack/sub', { recursive: true });
fs.writeFileSync(game + '/pack/a.txt', 'aaa');
fs.writeFileSync(game + '/pack/sub/b.txt', 'bbb');
fs.writeFileSync(listFile, Row('inputs:pack2', treeHash, { tree: true, lines: 'copy-from: game:pack\n' }));
r = Run('restore');
Check(r.code === 0 && fs.readFileSync(inputs + '/pack2/sub/b.txt', 'utf8') === 'bbb', '(6) a folder row is put back from a folder with the same tree hash');

// a file whose OWN FOLDERS are gone too (a clean-up takes whole folders, not single files): the folders are made again and the file is put back inside them
fs.writeFileSync(listFile, Row('inputs:lost/deep/one.rif', sha(levelBytes), { lines: 'copy-from: game:avp_rifs/One.RIF\n' }));
r = Run('restore');
Check(r.code === 0 && fs.existsSync(inputs + '/lost') && fs.statSync(inputs + '/lost').isDirectory() && fs.existsSync(inputs + '/lost/deep/one.rif') &&
	fs.readFileSync(inputs + '/lost/deep/one.rif').equals(levelBytes), '(6) a file whose folders are gone too is put back inside them, the folders made again');
r = Run('files');
Check(r.code === 0, '(6) and "files" passes on it');

// ---- (7) hash: what a row takes
r = Run('hash', []);
const direct = childProcess.spawnSync(process.execPath, [tool, 'hash', inputs + '/maps/one.rif'], { encoding: 'utf8' });
Check(direct.status === 0 && direct.stdout.trim() === 'sha256: ' + sha(levelBytes), '(7) "hash <file>" prints the hash a row takes');
const directTree = childProcess.spawnSync(process.execPath, [tool, 'hash', inputs + '/pack2'], { encoding: 'utf8' });
Check(directTree.status === 0 && directTree.stdout.trim() === 'tree-sha256: ' + treeHash, '(7) "hash <folder>" prints the tree hash');

// ---- (8) the tool opens no scenario's path and starts no program, downloads nothing: its source says so
const source = fs.readFileSync(tool, 'utf8');
Check(!/require\(['"](child_process|http|https|net|dns)['"]\)/.test(source) && !/\bfetch\(/.test(source) && !/\beval\(|new Function\(/.test(source), '(8) the checker requires no network, no child process, no eval');

// ---- (9) A THING "rows" CANNOT READ IS A REFUSAL, NEVER A SKIP (a reviewer's probes: each was a silent pass before)
// Each case makes a scenarios folder of its own and a list with one row, and asks "rows". RED FIRST: the refusing cases must fail in words; the plain one beside them must pass.
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)));
let caseNumber = 0;

function RowsOn(files, extra) {
	const folder = temp + '/s9-' + (++caseNumber);

	fs.mkdirSync(folder, { recursive: true });

	for (const [name, text] of Object.entries(files)) {
		fs.writeFileSync(folder + '/' + name, text);
	}

	return Run('rows', ['--scenarios', folder].concat(extra || []));
}

const named = 'level ' + textInputs + '/maps/one.rif\n';

r = RowsOn({ 'plain.txt': named });
Check(r.code === 0, '(9) the plain scenario beside the hostile ones passes');

r = RowsOn({ 'long-line.txt': named + 'expect ' + 'a'.repeat(20500) + '\n' });
Check(r.code === 1 && r.text.includes('long-line.txt:2') && r.text.includes('longer than') && r.text.includes('refused'), '(9) a line longer than the most is REFUSED, in words, never skipped');

r = RowsOn({ 'unc-back.txt': named + 'open \\\\server\\share\\secret.rif\n' });
Check(r.code === 1 && r.text.includes('unc-back.txt:2') && r.text.includes('network path'), '(9) a network path with backslashes (\\\\server\\share) is REFUSED');

r = RowsOn({ 'unc-fwd.txt': named + 'open //server/share/secret.rif\n' });
Check(r.code === 1 && r.text.includes('unc-fwd.txt:2') && r.text.includes('network path'), '(9) a network path with slashes (//server/share) is REFUSED');

r = RowsOn({ 'unc-quoted.txt': named + 'open "\\\\server\\share\\secret.rif"\n' });
Check(r.code === 1 && r.text.includes('network path'), '(9) a quoted network path is REFUSED');

r = RowsOn({ 'url.txt': named + 'expect the page https://example.org/help says so\n' });
Check(!r.text.includes('network path'), '(9) a web address (https://...) is not taken for a network path');

r = RowsOn({ 'up-back.txt': named + 'open ..\\..\\secret.rif\n' });
Check(r.code === 1 && r.text.includes('up-back.txt:2') && r.text.includes('..'), '(9) a relative path with ..\\ is REFUSED');

r = RowsOn({ 'up-fwd.txt': named + 'open ../secret.rif\n' });
Check(r.code === 1 && r.text.includes('up-fwd.txt:2') && r.text.includes('..'), '(9) a relative path with ../ is REFUSED');

r = RowsOn({ 'up-comment.txt': named + '# the level names go "..\\..\\x" here: a comment is not read\n' });
Check(r.code === 0, '(9) a comment line that talks about ..\\ is not read, so it is not refused');

r = RowsOn({ 'bad name.txt': named });
Check(r.code === 1 && r.text.includes('bad?name.txt') === false && r.text.includes('name has a letter other than') && r.text.includes('refused'), '(9) a scenario file whose name has a space is REFUSED, never skipped');

r = RowsOn({ 'big.txt': named + '#' + 'a'.repeat(2 * 1024 * 1024 + 10) + '\n' });
Check(r.code === 1 && r.text.includes('big.txt') && r.text.includes('bigger than'), '(9) a scenario file over 2 MiB is REFUSED, never skipped');

// a link in the scenarios folder (a machine without the right to make links says so, and this one case is not run there)
{
	const folder = temp + '/s9-link';

	fs.mkdirSync(folder, { recursive: true });
	fs.writeFileSync(temp + '/s9-target.txt', named);

	let made = true;

	try {
		fs.symlinkSync(temp + '/s9-target.txt', folder + '/linked.txt');
	} catch (e) {
		made = false;
		console.log('  skipped  (9) a linked scenario file: this machine cannot make a link (' + e.code + ')');
	}

	if (made) {
		r = Run('rows', ['--scenarios', folder]);
		Check(r.code === 1 && r.text.includes('linked.txt') && r.text.includes('link'), '(9) a linked scenario file is REFUSED, never skipped');
	}
}

// ---- (10) THE SHELL SCENARIOS: the inputs they copy in and run are named by the defaults of their *_FROM variables
const shellText = (more) => '#!/usr/bin/env bash\n# a scenario\nX=' + textInputs.replace(/^([A-Za-z]):/, (m, d) => '/' + d.toLowerCase()) + '\nfrom="${GAME_FROM:-$X/AvP-game-copy}"\ndlls="${DLLS_FROM:-$X/libs-test/bin}"\n' + (more || '');

fs.mkdirSync(inputs + '/AvP-game-copy', { recursive: true });
fs.mkdirSync(inputs + '/libs-test/bin', { recursive: true });
fs.writeFileSync(inputs + '/AvP-game-copy/a.txt', 'g');
fs.writeFileSync(inputs + '/libs-test/bin/x.dll', 'dll');
const gameTree = childProcess.spawnSync(process.execPath, [tool, 'hash', inputs + '/AvP-game-copy'], { encoding: 'utf8' }).stdout.trim().replace('tree-sha256: ', '');
const dllTree = childProcess.spawnSync(process.execPath, [tool, 'hash', inputs + '/libs-test/bin'], { encoding: 'utf8' }).stdout.trim().replace('tree-sha256: ', '');

fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)));
r = RowsOn({ 'first.sh': shellText(), 'plain.txt': named });
Check(r.code === 1 && r.text.includes('first.sh:4') && r.text.includes('inputs:AvP-game-copy') && r.text.includes('first.sh:5') && r.text.includes('inputs:libs-test/bin') && r.text.includes('no row'), '(10) a shell scenario\'s GAME_FROM and DLLS_FROM defaults with no row FAIL "rows", in words');

fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)) + Row('inputs:AvP-game-copy', gameTree, { tree: true }) + Row('inputs:libs-test/bin', dllTree, { tree: true }));
r = RowsOn({ 'first.sh': shellText(), 'plain.txt': named });
Check(r.code === 0 && r.text.includes('has a row'), '(10) the same scenario with its two tree rows passes');
r = Run('files');
Check(r.code === 0, '(10) and "files" checks both trees');

fs.writeFileSync(inputs + '/libs-test/bin/x.dll', 'dll but not the one');
r = Run('files');
Check(r.code === 1 && r.text.includes('REFUSED inputs:libs-test/bin'), '(10) a changed DLL in the libraries folder is REFUSED by "files" (the folder is read as a tree)');
fs.writeFileSync(inputs + '/libs-test/bin/x.dll', 'dll');

r = RowsOn({ 'odd.sh': shellText('other="${GAME_FROM:-$(dirname "$0")/x}"\n') });
Check(r.code === 1 && r.text.includes('odd.sh:6') && r.text.includes('not a plain drive path'), '(10) a default built with a command is REFUSED, never skipped');

r = RowsOn({ 'up.sh': shellText('up="${GAME_FROM:-$X/../elsewhere}"\n') });
Check(r.code === 1 && r.text.includes('up.sh:6') && r.text.includes('not a plain drive path'), '(10) a default with .. in it is REFUSED');

r = RowsOn({ 'nox.sh': '#!/usr/bin/env bash\nfrom="${GAME_FROM:-$X/AvP-game-copy}"\n' });
Check(r.code === 1 && r.text.includes('nox.sh:2') && r.text.includes('no plain X= line'), '(10) a default that uses $X where the script has no plain X= line is REFUSED');

// ---- (11) THE SECOND REVIEW: a network path after punctuation, and a later line that sets X
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)));

r = RowsOn({ 'comma.txt': named + 'do open,\\\\server\\share\\x.rif\n' });
Check(r.code === 1 && r.text.includes('comma.txt:2') && r.text.includes('network path'), '(11) a network path after a comma (open,\\\\server\\share) is REFUSED');

r = RowsOn({ 'semi.txt': named + 'x;\\\\server\\share\\x.rif\n' });
Check(r.code === 1 && r.text.includes('semi.txt:2') && r.text.includes('network path'), '(11) a network path after a semicolon is REFUSED');

r = RowsOn({ 'semi-fwd.txt': named + 'x;//server/share/x.rif\n' });
Check(r.code === 1 && r.text.includes('semi-fwd.txt:2') && r.text.includes('network path'), '(11) a network path with slashes after a semicolon is REFUSED');

r = RowsOn({ 'equals.txt': named + '#ini DataFolder=\\\\server\\share\n' });
Check(r.code === 1 && r.text.includes('equals.txt:2') && r.text.includes('network path'), '(11) a network path as the value of an #ini line is REFUSED');

r = RowsOn({ 'js-regex.txt': named + 'make-level node -e "const k=t.split(/\\r?\\n/).filter((l)=>!/^graphics\\\\envrnmts\\\\breakout;/i.test(l));const s=/[\\\\/]Tools([\\\\/]|$)/"\n' });
Check(!r.text.includes('network path'), '(11) the doubled backslashes of a regular expression in an inline script are not taken for a network path');

r = RowsOn({ 'drive-double.txt': named + 'note C:\\\\Windows and https://example.org/x\n' });
Check(!r.text.includes('network path'), '(11) C:\\\\ and https:// are not taken for a network path');

const shellWith = (second) => '#!/usr/bin/env bash\nX=' + textInputs.replace(/^([A-Za-z]):/, (m, d) => '/' + d.toLowerCase()) + '\n' + second + 'from="${GAME_FROM:-$X/maps/one.rif}"\n';

r = RowsOn({ 'x-twice.sh': shellWith('X=/c/outside\n') });
Check(r.code === 1 && r.text.includes('x-twice.sh:3') && r.text.includes('sets X again'), '(11) a second X= line is REFUSED (the first X is no longer the folder the default points to)');

for (const [name, line] of [['x-plus', 'X+=/more'], ['x-export', 'export X=/c/outside'], ['x-readonly', 'readonly X=/c/outside'], ['x-declare', 'declare -x X=/c/outside'], ['x-local', 'local X=/c/outside'], ['x-bare-export', 'export X'], ['x-after-semi', 'cd /tmp; X=/c/outside'], ['x-typeset', 'typeset X=/c/outside']]) {
	r = RowsOn({ [name + '.sh']: shellWith(line + '\n') });
	Check(r.code === 1 && r.text.includes(name + '.sh:3') && r.text.includes('sets X again'), '(11) "' + line + '" is REFUSED');
}

r = RowsOn({ 'x-once.sh': shellWith('realX=$(cd "$X" && pwd -P)\n') });
Check(r.code === 0, '(11) a name that only ends in X (realX=) is not a second X');

// ---- (12) THE THIRD REVIEW: X as an ALLOWLIST (only $X and ${X} after the one plain X= line), mixed separators in a network path, file:
// each form that used to pass with the FIRST X read is a refusal now, with the line's number
const xForms = [
	['x-eval', 'eval "X=/c/outside"'], ['x-bashc', 'bash -c "X=/c/outside"'], ['x-read', 'read X'], ['x-read-r', 'read -r X'], ['x-printf', 'printf -v X %s /c/outside'],
	['x-for', 'for X in /c/outside; do :; done'], ['x-default', ': ${X:=/c/outside}'], ['x-index', 'X[0]=/c/outside'], ['x-unset', 'unset X'], ['x-getopts', 'getopts a X'],
	['x-mapfile', 'mapfile X'], ['x-backtick', '`X=/c/outside`'], ['x-parens', '$(X=/c/outside)'], ['x-braces-length', 'echo ${#X}'], ['x-braces-sub', 'echo ${X:-/c/other}'],
];

for (const [name, line] of xForms) {
	r = RowsOn({ [name + '.sh']: shellWith(line + '\n') });
	Check(r.code === 1 && r.text.includes(name + '.sh:3') && (r.text.includes('sets X again') || r.text.includes('uses X in a form')), '(12) "' + line + '" is REFUSED');
}

r = RowsOn({ 'x-source.sh': shellWith('. ./other.sh\n') });
Check(r.code === 1 && r.text.includes('x-source.sh:3') && r.text.includes('reads another script'), '(12) a sourced script (". ./other.sh") is REFUSED');
r = RowsOn({ 'x-source2.sh': shellWith('cd /tmp && source ./other.sh\n') });
Check(r.code === 1 && r.text.includes('x-source2.sh:3') && r.text.includes('reads another script'), '(12) "source" after && is REFUSED');

r = RowsOn({ 'x-continued.sh': shellWith('Y=1 \\\nX=/c/outside\n') });
Check(r.code === 1 && r.text.includes('x-continued.sh:3'), '(12) X set on a continuation line (Y=1 \\ <newline> X=...) is REFUSED, at the first line\'s number');
r = RowsOn({ 'x-split-word.sh': shellWith('ex\\\nport X=/c/outside\n') });
Check(r.code === 1 && r.text.includes('x-split-word.sh:3'), '(12) a word split by a continuation (ex\\ <newline> port X=...) is REFUSED');
r = RowsOn({ 'x-split-assign.sh': shellWith('X\\\n=/c/outside\n') });
Check(r.code === 1 && r.text.includes('x-split-assign.sh:3'), '(12) an assignment split by a continuation is REFUSED');

r = RowsOn({ 'x-plain-uses.sh': shellWith('realX=$(cd "$X" && pwd -P)\nz="${X}/sub" w="$X/sub" v=$XY\nfrom2="${GAME_FROM:-$X/maps/one.rif}"\n') });
Check(!r.text.includes('uses X in a form') && !r.text.includes('sets X again'), '(12) $X, ${X}, $XY and realX are not refused');

for (const [name, text] of [['mixed-1', '\\/server/share/x.rif'], ['mixed-2', '/\\server\\share'], ['mixed-3', '/\\\\server\\share'], ['mixed-4', '\\//server/share/x.rif'], ['mixed-5', 'x;\\/server/share/x.rif'], ['file-url', 'file:///c:/secret.rif'], ['file-unc', 'FILE:\\\\server\\share\\x.rif']]) {
	r = RowsOn({ [name + '.txt']: named + 'open ' + text + '\n' });
	Check(r.code === 1 && r.text.includes(name + '.txt:2') && r.text.includes('network path'), '(12) "' + text + '" is REFUSED');
}

r = RowsOn({ 'file-words.txt': named + 'expect the status says file: nothing was saved\n' });
Check(!r.text.includes('network path'), '(12) the word "file:" in a sentence is not taken for a file address');

// ---- (13) THE PATHS ON THE COMMAND LINE ARE INPUT: each is checked before any use, in words, with exit 2 (the static scan found the roots and the list and the "hash" path used as they came)
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)));
const refused = (r2, part) => r2.code === 2 && r2.text.includes(part);

r = Run('rows', ['--inputs-root', 'relative/inputs']);
Check(refused(r, 'is not an absolute path'), '(13) a relative --inputs-root is REFUSED');
r = Run('rows', ['--game-root', 'inputs']);
Check(refused(r, 'is not an absolute path'), '(13) a relative --game-root is REFUSED');
r = Run('rows', ['--inputs-root', inputs + '/../elsewhere']);
Check(refused(r, '".." part'), '(13) a --inputs-root with a .. part is REFUSED');
r = Run('rows', ['--inputs-root', inputs + '/./maps']);
Check(refused(r, '".." part'), '(13) a --inputs-root with a . part is REFUSED');
r = Run('rows', ['--inputs-root', inputs + '/bad\x01name']);
Check(refused(r, 'control character'), '(13) a --inputs-root with a control character is REFUSED');
r = Run('rows', ['--inputs-root', '//server/share/inputs']);
Check(refused(r, 'is not an absolute path'), '(13) a network --inputs-root is REFUSED');
r = Run('rows', ['--inputs-root', temp + '/con']);
Check(refused(r, 'device'), '(13) a --inputs-root named as a Windows device is REFUSED');
r = Run('rows', ['--inputs-root', '']);
Check(refused(r, 'is empty') || refused(r, 'roots are given'), '(13) an empty --inputs-root is REFUSED');
r = Run('rows', ['--inputs-root', 'x'.repeat(5000)]);
Check(refused(r, 'is longer than'), '(13) a --inputs-root of 5,000 letters is REFUSED');

r = Run('files', ['--inputs-root', temp + '/no-such-folder']);
Check(refused(r, 'is not there'), '(13) "files": a --inputs-root that is not there is REFUSED, not trusted');
fs.mkdirSync(temp + '/s13-empty', { recursive: true });
r = Run('rows', ['--inputs-root', temp + '/no-such-folder', '--scenarios', temp + '/s13-empty']);
Check(r.code === 0, '(13) "rows" reads text only: a root that is not there is fine for it (CI has no folder)');
r = Run('files', ['--inputs-root', inputs + '/maps/one.rif']);
Check(refused(r, 'is not a plain folder'), '(13) "files": a --inputs-root that is a file is REFUSED');

{
	let linked13 = true;

	try {
		fs.symlinkSync(inputs, temp + '/inputs-link', 'junction');
	} catch (e) {
		linked13 = false;
		console.log('  skipped  (13) a root that is a link: this machine cannot make a link (' + e.code + ')');
	}

	if (linked13) {
		r = Run('files', ['--inputs-root', temp + '/inputs-link']);
		Check(refused(r, 'is a link'), '(13) "files": a --inputs-root that is a link is REFUSED, never followed');
		r = childProcess.spawnSync(process.execPath, [tool, 'hash', temp + '/inputs-link'], { encoding: 'utf8' });
		Check(r.status === 2 && (r.stderr || '').includes('is a link'), '(13) "hash" of a link is REFUSED');
		fs.rmSync(temp + '/inputs-link', { force: true });
	}
}

r = Run('rows', ['--list', 'list.txt']);
Check(refused(r, 'is not an absolute path'), '(13) a relative --list is REFUSED');
r = Run('rows', ['--list', temp + '/../list.txt']);
Check(refused(r, '".." part'), '(13) a --list with a .. part is REFUSED');
r = Run('rows', ['--list', inputs]);
Check(refused(r, 'is not a plain file'), '(13) a --list that is a folder is REFUSED');
r = Run('rows', ['--list', temp + '/no-such-list.txt']);
Check(refused(r, 'is not there'), '(13) a --list that is not there is REFUSED');
r = Run('rows', ['--scenarios', 'scenarios']);
Check(refused(r, 'is not an absolute path'), '(13) a relative --scenarios is REFUSED');
r = Run('rows', ['--scenarios', listFile]);
Check(refused(r, 'is not a plain folder'), '(13) a --scenarios that is a file is REFUSED');

for (const [what, argument] of [['a relative path', 'maps/one.rif'], ['a path with ..', inputs + '/../inputs/maps/one.rif'], ['a path that is not there', inputs + '/maps/none.rif'], ['a network path', '//server/share/x']]) {
	r = childProcess.spawnSync(process.execPath, [tool, 'hash', argument], { encoding: 'utf8' });
	Check(r.status === 2, '(13) "hash" of ' + what + ' is REFUSED (exit 2): ' + (r.stderr || '').trim().slice(0, 90));
}

// Guard: nothing is opened that a checked path does not hold (the module's own functions)
{
	const mod = require(tool);

	Check(mod.CheckedPath('maps', 'folder', false).why !== undefined, '(13) CheckedPath refuses a relative path');
	Check(mod.CheckedPath(inputs, 'folder', true).path === inputs, '(13) CheckedPath takes a plain folder and gives it back with /');

	let stopped = false;

	try {
		mod.Guard(inputs + '/maps/one.rif');
	} catch (e) {
		stopped = true;
	}

	Check(stopped, '(13) Guard stops a path before any folder was checked');
	mod.Trust(inputs);
	Check(mod.Guard(inputs + '/maps/one.rif') === inputs + '/maps/one.rif', '(13) Guard lets a path inside a checked folder through');

	for (const bad of [inputs + '/../outside.txt', temp + '/other/x.txt', inputs + '-sibling/x.txt', inputs.slice(0, -1)]) {
		stopped = false;

		try {
			mod.Guard(bad);
		} catch (e) {
			stopped = true;
		}

		Check(stopped, '(13) Guard stops ' + bad.slice(temp.length));
	}
}

// ---- (14) THE FOURTH REVIEW: line numbers after a joined continuation, a comment is not continued, eval / source / a standalone . anywhere on a line
const inX = textInputs.replace(/^([A-Za-z]):/, (m, d) => '/' + d.toLowerCase());
const shellLines = (lines) => '#!/usr/bin/env bash\nX=' + inX + '\n' + lines.join('\n') + '\n';

// A1: the number printed is the PHYSICAL line (the joined line began on line 3; the refused line is the fifth line of the file)
r = RowsOn({ 'a1-numbers.sh': shellLines(['a=1 \\', 'b=2', 'export X=/c/outside']) });
Check(r.code === 1 && r.text.includes('a1-numbers.sh:5:') && !r.text.includes('a1-numbers.sh:4:'), '(14) after a joined continuation the line number printed is the physical one (5, not 4)');
r = RowsOn({ 'a1-two.sh': shellLines(['a=1 \\', 'b=2 \\', 'c=3', 'd=4', 'export X=/c/outside']) });
Check(r.code === 1 && r.text.includes('a1-two.sh:7:'), '(14) two joined continuations: the number is still the physical line (7)');
r = RowsOn({ 'a1-first.sh': shellLines(['a=1 \\', 'export X=/c/outside']) });
Check(r.code === 1 && r.text.includes('a1-first.sh:3:'), '(14) the refusal inside a joined line is printed at the line it began on (3)');

// A2: a comment is not continued
r = RowsOn({ 'a2-comment.sh': shellLines(['# the copies go to C:\\', 'export X=/c/outside']) });
Check(r.code === 1 && r.text.includes('a2-comment.sh:4:') && r.text.includes('sets X again'), '(14) a comment ending in a backslash does not swallow the next line');
r = RowsOn({ 'a2-indented.sh': shellLines(['   # indented, ends in a backslash \\', 'export X=/c/outside']) });
Check(r.code === 1 && r.text.includes('a2-indented.sh:4:'), '(14) an indented comment ending in a backslash does not swallow the next line');

// A3: eval, source and a standalone . anywhere
for (const [name, line] of [['then-dot', 'if true; then . ./o.sh; fi'], ['do-source', 'for i in 1; do source ./o.sh; done'], ['brace-dot', '{ . ./o.sh; }'], ['assign-dot', 'x=1 . ./o.sh'], ['command-dot', 'command . ./o.sh'],
	['builtin-source', 'builtin source ./o.sh'], ['eval-cat', 'eval "$(cat o.sh)"'], ['eval-octal', "eval \"$'\\130=/c/outside'\""], ['eval-plain', 'eval "$text"'], ['pipe-dot', 'true | . ./o.sh'], ['paren-dot', '( . ./o.sh )'], ['semi-dot', 'true;. ./o.sh']]) {
	r = RowsOn({ ['a3-' + name + '.sh']: shellLines([line]) });
	Check(r.code === 1 && r.text.includes('a3-' + name + '.sh:3:') && r.text.includes('reads another script or text in'), '(14) "' + line + '" is REFUSED');
}

for (const [name, line] of [['bash-child', 'bash ./o.sh'], ['find-dot', 'find . -type f | wc -l'], ['word-evaluate', 'echo "evaluated sources"'], ['path-dots', 'ls ./x ../y/.'], ['cp-dot', 'cp -r "$tree/." "$keep/"'], ['sentence-dot', 'echo "done ."'], ['option-dot', 'git diff --stat=100 .']]) {
	r = RowsOn({ ['a3-ok-' + name + '.sh']: shellLines([line]) });
	Check(!r.text.includes('reads another script or text in'), '(14) "' + line + '" is not taken for a script read in');
}

// ---- (15) THE LAST ROUND: a dot after a case pattern, a quoted or escaped dot, "time"; an absent row goes through CheckedPath
for (const [name, line] of [['case-dot', 'case $a in a) . ./o.sh ;; esac'], ['quoted-dot', '"." ./o.sh'], ['single-dot', "'.' ./o.sh"], ['escaped-dot', '\\. ./o.sh'], ['time-dot', 'time . ./o.sh'], ['then-quoted', 'if true; then "." ./o.sh; fi'], ['case-quoted', "case $a in a) '.' ./o.sh ;; esac"], ['paren-close', '(true) . ./o.sh']]) {
	r = RowsOn({ ['a3b-' + name + '.sh']: shellLines([line]) });
	Check(r.code === 1 && r.text.includes('a3b-' + name + '.sh:3:') && r.text.includes('reads another script or text in'), '(15) "' + line + '" is REFUSED');
}

for (const [name, line] of [['case-echo', 'case $a in a) echo "." ;; esac'], ['find-quoted', 'find "." -type f'], ['echo-single', "echo '.' done"], ['time-plain', 'time ls ./x'], ['case-plain', 'case $a in a) ls ./x ;; esac']]) {
	r = RowsOn({ ['a3b-ok-' + name + '.sh']: shellLines([line]) });
	Check(!r.text.includes('reads another script or text in'), '(15) "' + line + '" is not taken for a script read in');
}

// an absent row (a folder the scenarios mean NOT to be there) is the list's own word: it goes through CheckedPath, and is only looked for, never opened
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)) + 'absent: C:/nul\nwhy: a test\n\n');
r = Run('files');
Check(r.code === 1 && r.text.includes('REFUSED absent path C:/nul') && r.text.includes('device'), '(15) an absent row naming a device (C:/nul) is REFUSED in words');
fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)) + 'absent: C:/Nowhere-scenario-inputs-test-x\nwhy: a test\n\n');
r = Run('files');
Check(r.code === 0, '(15) an absent row that names a plain folder that is not there passes');
if (onWindows) {
	fs.mkdirSync(temp + '/absent-here', { recursive: true });
	fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)) + 'absent: ' + temp + '/absent-here\nwhy: a test\n\n');
	r = Run('files');
	Check(r.code === 1 && r.text.includes('it is there and the scenarios mean it NOT to be'), '(15) an absent row that names a folder that IS there is still refused');
} else {
	console.log('  skipped  (15) an absent row that names a folder that IS there: an absent path is a drive path (C:/...) and this system has no drive to make one on');
}

// ---- (16) THE LAST NITS: "time -p ." and a redirection in front of the dot; a refused absent path is not counted as a row
for (const [name, line] of [['time-p', 'time -p . ./o.sh'], ['time-two', 'time -p -v . ./o.sh'], ['redirect-out', '>/dev/null . ./o.sh'], ['redirect-err', '2>&1 . ./o.sh'], ['redirect-in', '</dev/null . ./o.sh'], ['redirect-then', 'if true; then 2>/dev/null . ./o.sh; fi']]) {
	r = RowsOn({ ['n1-' + name + '.sh']: shellLines([line]) });
	Check(r.code === 1 && r.text.includes('n1-' + name + '.sh:3:') && r.text.includes('reads another script or text in'), '(16) "' + line + '" is REFUSED');
}

for (const [name, line] of [['cp-redirect', 'cp a.txt . 2>/dev/null'], ['time-plain', 'time ls -l ./x'], ['redirect-plain', 'ls >/dev/null ./x'], ['echo-redirect', 'echo done >/dev/null']]) {
	r = RowsOn({ ['n1-ok-' + name + '.sh']: shellLines([line]) });
	Check(!r.text.includes('reads another script or text in'), '(16) "' + line + '" is not taken for a script read in');
}

fs.writeFileSync(listFile, Row('inputs:maps/one.rif', sha(levelBytes)) + 'absent: C:/nul\nwhy: a test\n\n');
r = Run('files');
Check(r.code === 1 && r.text.includes('1 of 1 rows are as the list says, 1 absent path REFUSED') && !/\b-\d+ of/.test(r.text), '(16) a refused absent path is counted as itself, not against the rows ("1 of 1 rows ..., 1 absent path REFUSED")');

// ---- (17) THE NEW KINDS: pack, pc-only; the new fields: maker, reason (A1). RED FIRST: each of these was a refusal or an acceptance the old tool did not know
const hex = (s) => sha(Buffer.from(s));
const packRow = (path, extra) => 'input: pack:' + path + '\nwhat: a file of the community map pack\nkind: pack\nsha256: ' + hex('pack-' + path) + '\nfrom: the public zip of the community map pack\n' + (extra || '') + '\n';
const pcRow = (n, extra) => 'input: pc-only:' + n + '\nwhat: a hand-built level of a mapper\nkind: pc-only\nreason: no maker can make it from stock or the pack; a writer from its numbers would let it go\nfrom: a mapper\'s saved level, kept on one PC\n' + (extra || '') + '\n';
const madeRow = (name, maker) => 'input: ' + name + '\nwhat: a level made by a tool\nkind: made\nsha256: ' + hex('made-' + name) + '\nfrom: made by tools/make-x.js from the stock level\n' + (maker === undefined ? '' : 'maker: ' + maker + '\n') + '\n';

// sceneText: what one scene names, for a row that is refused when no scene names it (an unused pc-only row); none = a folder with no scenes
function ListIs(text, what, wantRefusal, sceneText) {
	fs.writeFileSync(listFile, text);

	let scenes = temp + '/empty-scenarios';

	if (sceneText !== undefined) {
		scenes = temp + '/one-scene';
		fs.mkdirSync(scenes, { recursive: true });
		fs.writeFileSync(scenes + '/n.txt', sceneText);
	}

	const got = Run('rows', ['--scenarios', scenes]);

	const good = wantRefusal ? (got.code === 1 && got.text.includes('LIST') && got.text.includes(wantRefusal)) : (got.code === 0 && !got.text.includes('LIST'));

	Check(good, '(17) ' + what + (wantRefusal ? ' is refused in words (' + wantRefusal + ')' : ' is accepted') + (good ? '' : ' [the tool said: ' + got.text.split('\n').slice(0, 2).join(' | ').slice(0, 200) + ']'));
}

fs.mkdirSync(temp + '/empty-scenarios', { recursive: true });
ListIs(packRow('maps/a.rif'), 'a pack row (pack:<path>, kind pack, a sha256)', null);
ListIs('input: pack:\nwhat: the community map pack itself, the public zip\nkind: pack\nsha256: ' + hex('the-zip') + '\nfrom: the public zip of the community map pack\n', 'the pack row of the zip itself (input pack:)', null);
ListIs(packRow('maps/a.rif', 'copy-from: C:/Users/x/pack/maps/a.rif\n'), 'a pack row with a path of this PC in a field', 'path');
ListIs(packRow('maps/a.rif').replace('kind: pack', 'kind: kept'), 'a pack:<path> name on a row that is not of kind pack', 'kind pack');
ListIs(packRow('maps/a.rif').replace('input: pack:maps/a.rif', 'input: inputs:maps/a.rif'), 'kind pack on a name that is not pack:<path>', 'kind pack');
ListIs(packRow('maps/../a.rif'), 'a pack name with ..', 'LIST');
ListIs(pcRow(7), 'a pc-only row (a number, a reason, no path, no hash needed)', null, 'level pc-only:7\n');
ListIs(pcRow(7, 'sha256: ' + hex('x') + '\n'), 'a pc-only row that gives its sha256', null, 'level pc-only:7\n');
ListIs(pcRow(7).replace(/reason: .*\n/, ''), 'a pc-only row with no reason', 'reason');
ListIs(pcRow(7, 'used-by: tests/scenarios/acceptance-x.txt\n'), 'a pc-only row with a path in a field (used-by)', 'path');
ListIs(pcRow(7).replace('from: a mapper', 'from: C:/Users/x/maps a mapper'), 'a pc-only row with a drive path in from', 'path');
ListIs(pcRow(7).replace('input: pc-only:7', 'input: pc-only:seven'), 'a pc-only name that is not a number', 'pc-only');
ListIs(pcRow(7).replace('input: pc-only:7', 'input: pc-only:a/b'), 'a pc-only name that is a path', 'pc-only');
ListIs(pcRow(7).replace('kind: pc-only', 'kind: kept'), 'a pc-only:<n> name on a row of another kind', 'pc-only');
ListIs(Row('inputs:maps/one.rif', sha(levelBytes), { lines: 'reason: because\n' }), 'a reason on a row that is not pc-only', 'reason');
ListIs(pcRow(7) + pcRow(7), 'a pc-only row twice', 'twice');

// the maker field
ListIs(madeRow('inputs:made/x.rif', 'node tools/make-x.js {inputs}/made/x.rif --from stock'), 'a made row with a maker (node, a script of tools/, {inputs})', null);
ListIs(madeRow('inputs:made/x.rif', 'node tests/make-x.js {inputs}/made/x.rif'), 'a maker in tests/', null);
ListIs(Row('inputs:maps/one.rif', sha(levelBytes), { lines: 'maker: node tools/make-x.js\n' }), 'a maker on a row that is not made', 'maker');
for (const [what, words] of [['a program other than node', 'cmd tools/make-x.js'], ['a script outside tools/ and tests/', 'node openinteng/make-x.js'], ['a script with ..', 'node tools/../x.js'], ['a ; in the words', 'node tools/make-x.js {inputs}/a; calc'], ['an & in the words', 'node tools/make-x.js a&b'], ['a placeholder that is not {inputs}', 'node tools/make-x.js {datadir}/a'], ['a drive path', 'node tools/make-x.js C:/a/b'], ['a quote', 'node tools/make-x.js "a b"'], ['a pipe', 'node tools/make-x.js a|b'], ['a backslash', 'node tools\\make-x.js'], ['no script', 'node'], ['a script that is not .js', 'node tools/make-x.txt']]) {
	ListIs(madeRow('inputs:made/x.rif', words), 'a maker with ' + what, 'maker');
}

// ---- (18) WHAT A SCENE MAY NAME (A2): {inputs}, {pack}, pc-only:<n> need their row; {datadir} is a row when there is one
function RowsWith(listText, sceneText, extra) {
	fs.writeFileSync(listFile, listText);
	return RowsOn({ 'n.txt': sceneText }, extra);
}

const ownRows = Row('inputs:maps/one.rif', sha(levelBytes));
r = RowsWith(ownRows, 'level {inputs}/maps/one.rif\n');
Check(r.code === 0, '(18) a scene naming {inputs}/<path> with its row passes');
r = RowsWith(ownRows, 'level {inputs}/maps/two.rif\n');
Check(r.code === 1 && r.text.includes('n.txt:1') && r.text.includes('inputs:maps/two.rif') && r.text.includes('no row'), '(18) {inputs}/<path> with no row is refused, in words');
r = RowsWith(ownRows + packRow('maps/a.rif'), 'level {pack}/maps/a.rif\n');
Check(r.code === 0, '(18) a scene naming {pack}/<path> with its row passes');
r = RowsWith(ownRows, 'level {pack}/maps/a.rif\n');
Check(r.code === 1 && r.text.includes('pack:maps/a.rif') && r.text.includes('no row'), '(18) {pack}/<path> with no row is refused');
r = RowsWith(ownRows + pcRow(7), 'level pc-only:7\n');
Check(r.code === 0, '(18) a scene naming pc-only:<n> with its row passes');
r = RowsWith(ownRows + pcRow(7), 'level pc-only:8\n');
Check(r.code === 1 && r.text.includes('pc-only:8') && r.text.includes('no row'), '(18) pc-only:<n> with no row is refused');
r = RowsWith(ownRows, 'level {inputs}/maps/{name}.rif\nlevel {datadir}-outside-x/y\n');
Check(r.code === 0, '(18) a name with a {placeholder} inside it, and a sibling of {datadir}, are made for each run: no input');
r = RowsWith(ownRows, '# level {inputs}/maps/two.rif\nlevel {inputs}/maps/one.rif\n');
Check(r.code === 0, '(18) a comment naming an input is not read');
r = RowsWith(ownRows, 'make-level cmd /c copy /y "{inputs}\\maps\\one.rif" {exedir}x.rif\n');
Check(r.code === 0, '(18) a backslash after the placeholder (cmd\'s copy) names the same input');
r = RowsWith(ownRows, 'level {inputs}/maps/../../x.rif\n');
Check(r.code === 1 && r.text.includes('..'), '(18) a placeholder path with .. is refused');

const gameRow = Row('game:avp_rifs/One.RIF', sha(levelBytes));
r = RowsWith(ownRows + gameRow, 'level {datadir}/avp_rifs/One.RIF\n');
Check(r.code === 0 && !r.text.includes('without a row'), '(18) {datadir}/<path> with a game: row is used, and not counted as one without');
r = RowsWith(ownRows + gameRow, 'level {datadir}/avp_rifs/One.RIF\nmake-level node x.js {datadir}/avp_rifs/Made-by-the-scene.rif\nlevel {datadir}/avp_rifs/Made-by-the-scene.rif\n');
Check(r.code === 0 && /1 \{datadir\} path without a row/.test(r.text), '(18) {datadir}/<path> with no row is NOT refused; it is counted, said once for the path ("1 {datadir} path without a row")');
r = RowsWith(ownRows + Row('game:avp_rifs/Made.rif', sha(levelBytes)).replace('kind: kept', 'kind: made'), 'level {datadir}/avp_rifs/Made.rif\n');
Check(r.code === 1 && r.text.includes('game:avp_rifs/Made.rif') && r.text.includes('made'), '(18) a {datadir}/<path> whose row is made is refused: a made file lives under {inputs}');
r = RowsWith(ownRows + gameRow, 'level {datadir}/avp_rifs/../x.rif\n');
Check(r.code === 1 && r.text.includes('..'), '(18) a {datadir} path with .. is refused');

// an unused pc-only row is refused, an unused row of another kind is a note
r = RowsWith(ownRows + pcRow(7), 'level {inputs}/maps/one.rif\n');
Check(r.code === 1 && r.text.includes('pc-only:7') && r.text.includes('unused'), '(18) a pc-only row no scene names is refused as unused');
r = RowsWith(ownRows + Row('inputs:maps/zzz.rif', sha(levelBytes)), 'level {inputs}/maps/one.rif\n');
Check(r.code === 0 && r.text.includes('note: no scenario names inputs:maps/zzz.rif'), '(18) an unused row of another kind stays a note');

// ---- (19) THE CEILINGS (A2): both are constants in the tool a review sees
const toolModule = require(tool);
Check(Number.isInteger(toolModule.kMostAbsolutePaths) && toolModule.kMostAbsolutePaths > 0, '(19) the tool holds kMostAbsolutePaths, a whole number');
Check(Number.isInteger(toolModule.kMostPcOnlyRows) && toolModule.kMostPcOnlyRows === 46, '(19) the tool holds kMostPcOnlyRows, 46 on the day the rows\' tooling lands');

const absLine = 'level ' + textInputs + '/maps/one.rif\n';
r = RowsWith(ownRows, absLine.repeat(3));
Check(r.code === 0 && /absolute paths: 3 /.test(r.text) && r.text.includes('at most ' + toolModule.kMostAbsolutePaths), '(19) the count of absolute paths is printed each run, with its ceiling');
r = RowsWith(ownRows, absLine.repeat(toolModule.kMostAbsolutePaths));
Check(r.code === 0, '(19) exactly the ceiling of absolute paths passes');
r = RowsWith(ownRows, absLine.repeat(toolModule.kMostAbsolutePaths + 1));
Check(r.code === 1 && r.text.includes('absolute paths: ' + (toolModule.kMostAbsolutePaths + 1)) && r.text.includes('over the ceiling'), '(19) one absolute path more than the ceiling FAILS rows, in words');
r = RowsWith(ownRows, 'level C:/Scenario-inputs-test/inputs/maps/one.rif\nverify C:/Elsewhere/tools/verify_x.exe {copy}\n');
Check(/absolute paths: 2 /.test(r.text), '(19) a program\'s absolute path is an absolute path too');

let manyPc = '';

for (let n = 1; n <= toolModule.kMostPcOnlyRows; n++) {
	manyPc += pcRow(n);
}

fs.writeFileSync(listFile, ownRows + manyPc);
{
	const sceneNames = [];

	for (let n = 1; n <= toolModule.kMostPcOnlyRows + 1; n++) {
		sceneNames.push('level pc-only:' + n);
	}

	r = RowsOn({ 'n.txt': sceneNames.slice(0, toolModule.kMostPcOnlyRows).join('\n') + '\n' });
	Check(r.code === 0 && r.text.includes('pc-only rows: ' + toolModule.kMostPcOnlyRows), '(19) exactly the pc-only ceiling passes, and the count is printed');
	fs.writeFileSync(listFile, ownRows + manyPc + pcRow(toolModule.kMostPcOnlyRows + 1));
	r = RowsOn({ 'n.txt': sceneNames.join('\n') + '\n' });
	Check(r.code === 1 && r.text.includes('over the ceiling') && r.text.includes('pc-only'), '(19) one pc-only row more than the ceiling FAILS rows');
}

fs.rmSync(temp, { recursive: true, force: true });
console.log(failed + ' failed');
process.exitCode = failed === 0 ? 0 : 1;
