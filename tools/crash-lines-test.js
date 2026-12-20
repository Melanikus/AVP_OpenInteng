// crash-lines-test.js: the test of tools/crash-lines.js. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
//
// The tool opens no file and starts no program: the crash log comes on standard input, and it prints the addr2line command for a person to run, or reads addr2line's output from standard input and
// writes the names. What is tested is what it WILL do with words that come from a crashed program on a machine we do not control (Tao 3): the good record read right; the newer shapes of the format;
// each way a line can be wrong refused, said ONCE, never used; the commands it prints exact and never made from a word of the log but the offsets it wrote again itself; addr2line's output paired with
// the places or refused when it does not fit; and, from its own source, that it has no way to open a file or start a program.
//
// Use, from the repository's root: node tools/crash-lines-test.js. It prints "ok" or "FAILED" for each check and gives back 1 if any failed.
'use strict';

const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');
const tool = require('./crash-lines.js');

let failed = 0;

function check(good, what) {
	console.log(`  ${good ? 'ok' : 'FAILED'}  ${what}`);
	failed += good ? 0 : 1;
}

const GOOD = [
	'crash: code SIGSEGV (11) at open_inteng+1A2B3, address 0x0',
	'crash: on the stack: open_inteng+1A2B3 open_inteng+9F00 libc.so.6+29D90 ? 0x7f12345678 open_inteng+4C',
	'crash: build abc123def456',
	'crash: open level demo.rif, screen Object Placement'
];

const parse = (lines) => tool.parseRecords(lines.join('\n') + '\n');

// ---- the good record
{
	const { records, said } = parse(GOOD);
	const r = records[0];

	check(records.length === 1 && said.length === 0, 'a good record is read, and nothing is said');
	check(r && r.signal === 'SIGSEGV' && r.number === 11 && r.address === '0x0' && r.at.file === 'open_inteng' && r.at.offset === '1A2B3', 'its signal, number, address and place are right');
	check(r && r.stack.length === 5 && r.stack[2].file === 'libc.so.6' && r.stack[3].unknown === '0x7f12345678' && r.stack[4].offset === '4C', 'its stack has 5 places, one in a library, one in nothing loaded ("? 0x..")');
	check(r && r.build === 'abc123def456' && r.level === 'demo.rif' && r.screen === 'Object Placement', 'its build, level and screen are read');
	const lowZero = parse(['crash: code SIGSEGV (11) at open_inteng+000A2B3, address 0x0']).records[0];
	check(lowZero && lowZero.at.offset === 'A2B3', 'leading zeros of an offset are dropped');
}

// ---- the new shapes of the format (Apone's notes, 12-20)
{
	const abort = parse(['crash: code SIGABRT (6) at libc.so.6+9A5FC, address none', 'crash: on the stack: libc.so.6+9A5FC open_inteng+9F00']);
	check(abort.records.length === 1 && abort.said.length === 0 && abort.records[0].address === 'none', 'a signal the program sent itself (abort) has "address none": read, nothing said');
	const cut = parse([GOOD[0], GOOD[1], 'crash: places may be wrong: the list of mappings was cut', GOOD[2], GOOD[3]]);
	check(cut.records.length === 1 && cut.said.length === 0 && cut.records[0].placesMayBeWrong === true, 'the line "crash: places may be wrong: the list of mappings was cut" is read, and noted on the record');
	const text = tool.reportLines(cut.records[0], null).join('\n');
	check(/places may be wrong/i.test(text), 'the report says the places may be wrong');
}

// ---- hostile lines: each refused, said once, never used
const hostileCases = [
	['a signal that is not one of the five', GOOD[0].replace('SIGSEGV (11)', 'SIGKILL (9)')],
	['a signal number of 4 digits', GOOD[0].replace('(11)', '(1111)')],
	['an address that is not hex', GOOD[0].replace('0x0', '0xZZ')],
	['a crashing place with a space in its file name', GOOD[0].replace('open_inteng+1A2B3', 'open inteng+1A2B3')],
	['a crashing place with a folder in its file name', GOOD[0].replace('open_inteng+1A2B3', '../../etc/passwd+1A2B3')],
	['a crashing place that is a shell command', GOOD[0].replace('open_inteng+1A2B3', '$(touch_x)+1A2B3')],
	['a crashing place with lower-case hex', GOOD[0].replace('+1A2B3', '+1a2b3')],
	['a crashing place with a 17-digit offset', GOOD[0].replace('+1A2B3', '+' + '1'.repeat(17))],
	['a crashing place with no offset', GOOD[0].replace('+1A2B3', '+')],
	['a crashing place with a name of 129 letters', GOOD[0].replace('open_inteng', 'a'.repeat(129))]
];

for (const [what, line] of hostileCases) {
	const { records, said } = parse([line, GOOD[1]]);

	check(records.length === 0 && said.length >= 1, `${what}: refused and said`);
}

{
	const bad = [
		['a stack word with a space in a file name', 'crash: on the stack: open_inteng+1A libc so+1B'],
		['a stack word that is a shell command', 'crash: on the stack: open_inteng+1A ;rm+1B'],
		['a stack word with a folder', 'crash: on the stack: open_inteng+1A /usr/lib/libc.so.6+1B'],
		['a stack word with lower-case hex', 'crash: on the stack: open_inteng+1a'],
		['a "?" with no address after it', 'crash: on the stack: open_inteng+1A ?'],
		['a "?" with a bad address', 'crash: on the stack: open_inteng+1A ? 12345'],
		['33 places (the most is 32)', 'crash: on the stack:' + ' open_inteng+1'.repeat(33)],
		['no place at all', 'crash: on the stack:']
	];

	for (const [what, line] of bad) {
		const { records, said } = parse([GOOD[0], line]);

		check(records.length === 1 && records[0].stack === null && said.length === 1, `${what}: the stack line is refused and said once; the record is kept without a stack`);
	}

	const thirtyTwo = parse([GOOD[0], 'crash: on the stack:' + ' open_inteng+1'.repeat(32)]);
	check(thirtyTwo.records[0].stack && thirtyTwo.records[0].stack.length === 32 && thirtyTwo.said.length === 0, '32 places (the most) are read');

	const thousands = parse([GOOD[0], 'crash: on the stack:' + ' open_inteng+1A'.repeat(5000)]);
	check(thousands.said.length === 1 && thousands.records[0].stack === null, 'thousands of places: refused, said once (the line is cut to 80 letters in the words)');
	check(thousands.said.every((words) => words.length < 400), 'what is said of a huge line is short');
}

{
	const start = Date.now();
	const big = parse([GOOD[0], 'crash: on the stack: ' + 'x'.repeat(2000000), GOOD[2]]);

	check(Date.now() - start < 3000, 'a line of 2,000,000 letters is read in under 3 seconds');
	check(big.said.length === 1 && big.said[0].length < 300, 'and is said once, cut short');
	const noise = parse([GOOD[0], 'crash: build ' + 'b'.repeat(201)]);
	check(noise.said.length === 1 && noise.records[0].build === null, 'a build line of 201 letters (the most is 200) is refused');
	const odd = parse([GOOD[0], 'crash: build ab\x1b[31mcd\x07ef', 'crash: open level \x1b]0;x\x07.rif, screen Sé']);
	check(odd.records[0].build === 'ab?[31mcd?ef' && !/[\x00-\x1f\x7f-￿]/.test(odd.records[0].level + odd.records[0].screen), 'control letters and letters outside printable ASCII in the build, level and screen are made "?"');
	const longWord = parse([GOOD[0], 'crash: build ' + 'c'.repeat(200)]);
	check(longWord.records[0].build.length <= 83, 'a build of 200 letters is printed cut at 80 (and "...")');
}

{
	const order = parse([GOOD[1], GOOD[0]]);
	check(order.records.length === 1 && order.records[0].stack === null && order.said.length === 1, 'a stack line BEFORE its crash line is said and not used');
	const twice = parse([GOOD[0], GOOD[1], GOOD[1]]);
	check(twice.said.length === 1 && twice.records[0].stack.length === 5, 'a second stack line is said and the first is kept');
	const orphan = parse([GOOD[2], GOOD[3]]);
	check(orphan.records.length === 0 && orphan.said.length === 2, 'build and level lines with no crash line before them are said, not used');
	const unknown = parse([GOOD[0], 'crash: something else we do not know', GOOD[1]]);
	check(unknown.said.length === 1 && unknown.records[0].stack !== null, 'a "crash: " line of no known kind is said once, and the record goes on');
	const silent = tool.parseRecords('hello\nnot a crash line\n  crash: indented\n' + GOOD.join('\n') + '\nfoo bar\n');
	check(silent.records.length === 1 && silent.said.length === 0, 'lines that do not begin "crash: " are ignored without a word, indented ones too');
	const crlf = tool.parseRecords(GOOD.join('\r\n') + '\r\n');
	check(crlf.records.length === 1 && crlf.said.length === 0, 'a log with CR LF line ends is read');
	let many = [];

	for (let i = 0; i < 20; i++) {
		many = many.concat(GOOD);
	}

	const sixteen = parse(many);
	check(sixteen.records.length === 16 && sixteen.said.length === 1, '20 records: the first 16 are read and the rest is said once');
	const garbage = tool.parseRecords(Buffer.from([0, 1, 2, 255, 254, 10, 0x63, 0x72, 10]).toString('latin1'));
	check(garbage.records.length === 0 && garbage.said.length === 0, 'binary garbage with no "crash: " line gives no record and no noise');
}

// ---- the commands it prints
{
	const { records } = parse(GOOD);
	const r = records[0];

	check(tool.commandFor(r) === 'addr2line -f -C -e <open_inteng, or its .debug file> 0x1A2B3 0x9EFF 0x4B', 'the command for a record: the program\'s places only, a caller\'s place one byte before (0x9F00 asked as 0x9EFF, 0x4C as 0x4B), the library and the "?" place left out');
	check(tool.commandFor(parse(['crash: code SIGSEGV (11) at libc.so.6+9A5FC, address none', 'crash: on the stack: libc.so.6+9A5FC']).records[0]) === null, 'a record with no place of the program has no command');
	check(tool.commandFor(parse([GOOD[0]]).records[0]) === null, 'a record with no stack has no command');
	const zero = parse(['crash: code SIGSEGV (11) at open_inteng+0, address 0x0', 'crash: on the stack: open_inteng+0 open_inteng+0']).records[0];
	check(tool.commandFor(zero) === 'addr2line -f -C -e <open_inteng, or its .debug file> 0x0 0x0', 'a caller at offset 0 is asked as 0x0 (never below zero)');
	const hostile = parse(['crash: code SIGSEGV (11) at open_inteng+1A, address 0x0', 'crash: on the stack: open_inteng+1A open_inteng+FFFFFFFFFFFFFFFF']).records[0];
	check(tool.commandFor(hostile) === 'addr2line -f -C -e <open_inteng, or its .debug file> 0x1A 0xFFFFFFFFFFFFFFFE', 'the biggest offset (16 hex digits) is asked as itself minus one, written again by the tool');
	const lines = tool.reportLines(r, null).join('\n');
	check(/a library of the system: no file of ours covers it/.test(lines) && /an address in nothing that is loaded/.test(lines), 'the report says in words that a library place is only context and a "?" place is in nothing loaded');
}

// ---- addr2line's own words (recorded 2026-12-20 from binutils 2.42 on a small program made with gcc -g)
{
	check(tool.nameFrom('middle', '/tmp/tmp.SaYhjpSbzi/t.c:3') === 'middle  t.c:3', 'with the debug file: "middle", a path and :3, written "middle  t.c:3" (the build machine\'s folder is cut)');
	check(tool.nameFrom('middle', '??:?') === 'middle', 'on the stripped program (names only): "middle" and "??:?" give "middle"');
	check(tool.nameFrom('??', '??:0') === null, 'for an address it knows nothing about: "??" and "??:0" give no name');
	check(tool.nameFrom('Editor_Frobnicate(int)', '/home/runner/work/x/editor_main.cpp:1234 (discriminator 3)') === 'Editor_Frobnicate(int)  editor_main.cpp:1234', '"(discriminator N)" and the folder are cut');
	check(!/\x1b|[^\x20-\x7e]/.test(tool.nameFrom('weird\x1b[31m', 'a\u00e9b\x07:9') || ''), 'escape and non-ASCII letters in a name are made "?"');
	check(tool.nameFrom('x'.repeat(2000000), 'y'.repeat(2000000)).length < 500, 'a name of 2,000,000 letters is cut short');
}

// ---- pairing addr2line's output with the places
{
	const two = parse(GOOD.concat(GOOD)).records;
	const fine = 'Editor_A\na.cpp:1\nEditor_B\nb.cpp:2\nEditor_C\nc.cpp:3\nEditor_A\na.cpp:1\nEditor_B\nb.cpp:2\nEditor_C\nc.cpp:3\n';
	const done = tool.pairNames(two, fine);

	check(done.all && done.all.length === 2 && done.all[0][0] === 'Editor_A  a.cpp:1' && done.all[0][4] === 'Editor_C  c.cpp:3' && done.all[1][4] === 'Editor_C  c.cpp:3', 'two records of 3 program places each: 12 lines of output are paired with them in order, by the place\'s index in the stack');
	check(done.all[0][2] === undefined && done.all[0][3] === undefined && done.all[0][1] === 'Editor_B  b.cpp:2', 'a library place gets no name; the program\'s callers do');
	check(tool.pairNames(two, fine + 'extra\n').why && tool.pairNames(two, 'only\none\n').why && tool.pairNames(two, '').why, 'output of the wrong length (more, fewer, none) is refused, with words');
	const stripped = tool.pairNames(parse(GOOD).records, 'f1\n??:?\nf2\n??:?\nf3\n??:?\n');
	check(stripped.all[0][0] === 'f1' && stripped.all[0][1] === 'f2', 'the stripped program\'s "name, ??:?" rows give the names alone');
}

// ---- the whole tool as a function of its input
{
	const log = GOOD.join('\n') + '\n';
	let r = tool.run([], log);

	check(r.code === 0 && r.out.some((l) => /to name the places of the program, run: addr2line -f -C -e <open_inteng, or its \.debug file> 0x1A2B3 0x9EFF 0x4B/.test(l)), 'mode 1: exit 0 and the command is printed');
	r = tool.run(['--names'], log + '--- addr2line\nA\na.cpp:1\nB\nb.cpp:2\nC\nc.cpp:3\n');
	check(r.code === 0 && r.out.some((l) => /#0 .*A  a\.cpp:1/.test(l)) && r.out.some((l) => /#4 .*C  c\.cpp:3/.test(l)) && !r.out.some((l) => /to name the places/.test(l)), 'mode 2: the names are written beside the places, and no command is printed');
	r = tool.run(['--names'], log.replace(/\n/g, '\r\n') + '--- addr2line\r\nA\r\na.cpp:1\r\nB\r\nb.cpp:2\r\nC\r\nc.cpp:3\r\n');
	check(r.code === 0 && r.out.some((l) => /#0 .*A  a\.cpp:1/.test(l)), 'mode 2 with CR LF line ends everywhere');
	check(tool.run(['--names'], log).code === 2, 'mode 2 with no "--- addr2line" line: exit 2');
	check(tool.run(['--names'], log + '--- addr2line\nA\na.cpp:1\n').code === 1, 'mode 2 with output that does not fit the places: exit 1');
	check(tool.run(['--nonsense'], log).code === 2 && tool.run(['--names', '--names'], log).code === 2 && tool.run(['x.txt'], log).code === 2 && tool.run(['-e', '/etc/passwd'], log).code === 2, 'any other word on the command line (a file name, an option, two --names): exit 2, nothing read or run');
	r = tool.run([], 'hello\nnothing here\n');
	check(r.code === 1 && r.err.some((l) => /no crash record/.test(l)), 'an input with no record: exit 1, said');
	r = tool.run([], '');
	check(r.code === 1, 'an empty input: exit 1');
	const hostile = tool.run([], GOOD[0].replace('open_inteng+1A2B3', '$(touch_pwned)+1A2B3') + '\n' + GOOD[1] + '\n');
	check(hostile.code === 1 && !hostile.out.some((l) => /touch_pwned/.test(l)), 'a place that is a shell command is refused and never appears in what is printed as a command');
	const everyWord = tool.run([], GOOD.join('\n') + '\ncrash: build ' + 'x;rm -rf /'.repeat(3) + '\n');
	check(everyWord.out.every((l) => !/addr2line.*rm -rf/.test(l)), 'a word of the log (the build line) never reaches the printed command: only the offsets the tool wrote again');
}

// ---- the tool has no way to open a file or start a program: read its own source
{
	const source = fs.readFileSync(path.join(__dirname, 'crash-lines.js'), 'utf8');

	check(!/child_process|execFile|execSync|spawn|\beval\(|new Function\(/.test(source.replace(/^\/\/.*$/gm, '')), 'the code has no child_process, exec, spawn, eval or Function (comments are not code)');
	check(!/require\('path'\)|readFileSync|readFile\b|openSync|createReadStream|writeFile|createWriteStream|appendFile/.test(source.replace(/^\/\/.*$/gm, '')), 'the code opens no file: no path module, no readFile, openSync or stream; only readSync of descriptor 0');
	check((source.match(/fs\.readSync\(/g) || []).length === 1 && /fs\.readSync\(0,/.test(source), 'the one read is fs.readSync(0, ...), standard input');
}

// ---- really through standard input (a child of this test, node itself, nothing from the log in its arguments)
{
	const toolFile = path.join(__dirname, 'crash-lines.js');
	const log = GOOD.join('\n') + '\n';
	let r = spawnSync(process.execPath, [toolFile], { input: log, encoding: 'utf8' });

	check(r.status === 0 && /to name the places of the program, run: addr2line/.test(r.stdout), 'run as a program, mode 1: exit 0 and the command on standard output');
	r = spawnSync(process.execPath, [toolFile, '--names'], { input: log + '--- addr2line\nA\na.cpp:1\nB\nb.cpp:2\nC\nc.cpp:3\n', encoding: 'utf8' });
	check(r.status === 0 && /A  a\.cpp:1/.test(r.stdout), 'run as a program, mode 2: the names');
	r = spawnSync(process.execPath, [toolFile], { input: Buffer.alloc(16 * 1024 * 1024 + 4096, 0x61), encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 });
	check(r.status === 1 && /nothing is read/.test(r.stderr), 'more than 16 MB on standard input: refused, exit 1');
	r = spawnSync(process.execPath, [toolFile, 'some-file.txt'], { input: log, encoding: 'utf8' });
	check(r.status === 2 && r.stdout === '', 'run with a file name: exit 2 and nothing printed');
}

console.log(failed ? `SOME CHECKS FAILED (${failed})` : 'All checks passed');
process.exit(failed ? 1 : 0);
