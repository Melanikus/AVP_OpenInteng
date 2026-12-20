// crash-lines.js: reads the crash lines the Linux editor writes and says, for each place, the exact command that turns it into a function and a line; and, given the output of those
// commands, writes the names beside the places. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE TOOL DOES LESS ON PURPOSE. The log it reads comes from someone else's machine (a crashed program's last words), so it is hostile input; the safest thing to do with it is almost nothing:
// this tool opens NO file (the log comes on STANDARD INPUT), starts NO program (it PRINTS the addr2line command for a person to run, or reads addr2line's own output from standard input), and so
// has no path and no command that anything in the log could reach. It only reads lines, checks each against the crash record's format (docs/CRASH-RECORD-FORMAT.md), and writes words.
//
// MODE 1, the commands:   node tools/crash-lines.js < avp_log.txt
//   For each record: the signal, the place of the failing instruction, the build, the level and the screen, the stack, and ONE addr2line command for the program's places:
//     addr2line -f -C -e <the program or its .debug file> 0xA0CFDF 0x9EFF ...
//   (a caller's place is a RETURN address, so it is asked one byte before). A library's place is only context: no file of ours covers it.
// MODE 2, the names:      { cat avp_log.txt; echo '--- addr2line'; <the commands of mode 1, run>; } | node tools/crash-lines.js --names
//   The log, then a line of exactly `--- addr2line`, then what addr2line printed (two lines for each place, in order, record after record). The names are written beside the places.
//
// EVERY LINE OF THE LOG IS CHECKED (Tao 3): only lines that begin "crash: " are looked at, at most 16 records; each line must match its form exactly (the signal's name is one of five; a place is
// letters, digits . _ - then + then capital hex; an unknown place is the pair "? 0x<hex>"; at most 32 places); a line that does not is said once, with its number and its first letters cut to
// printable ones, and is not used; the build, level and screen words are printed after every letter outside 0x20-0x7E is made a "?" and cut at 80 letters. At most 16 MB are read.
// It gives back 0 when it read a record, 1 when it found none or refused the input, 2 for a wrong use.
'use strict';

const fs = require('fs');

const MOST_LOG_BYTES = 16 * 1024 * 1024;
const MOST_RECORDS = 16;
const MOST_PLACES = 32;
const MOST_WORDS = 80;
const PROGRAM = 'open_inteng';   // the one program a place names that a file of ours covers
const SIGNALS = ['SIGSEGV', 'SIGBUS', 'SIGFPE', 'SIGILL', 'SIGABRT'];

const PLACE = /^([A-Za-z0-9._-]{1,128})\+([0-9A-F]{1,16})$/;
const NOWHERE = /^0x[0-9a-f]{1,16}$/;
const CODE_LINE = /^crash: code (SIGSEGV|SIGBUS|SIGFPE|SIGILL|SIGABRT) \(([0-9]{1,3})\) at (\S+(?: 0x[0-9a-f]{1,16})?), address (0x[0-9a-f]{1,16}|none)$/;
const STACK_LINE = /^crash: on the stack:((?: [^ ]+)+)$/;
// A line that may follow the stack line: the list of mappings the handler read was cut, so a place may be named wrong (written by the handler; docs/CRASH-RECORD-FORMAT.md)
const WRONG_LINE = /^crash: places may be wrong: the list of mappings was cut$/;
const BUILD_LINE = /^crash: build (.{1,200})$/;
const LEVEL_LINE = /^crash: open level (.{1,200}), screen (.{1,200})$/;

// What is printed of a word from the log: only printable ASCII, the rest a "?", at most MOST_WORDS letters
function tame(words, most = MOST_WORDS) {
	let out = '';

	for (const letter of String(words).slice(0, most)) {
		const code = letter.charCodeAt(0);

		out += (code >= 0x20 && code <= 0x7e) ? letter : '?';
	}

	return out + (String(words).length > most ? '...' : '');
}

// One place from its words: {file, offset} (the offset in capital hex, no leading zeros), {unknown: '0x..'}, or null when the words are no place
function readPlace(first, second) {
	if (first === '?') {
		return (second !== undefined && NOWHERE.test(second)) ? { unknown: second } : null;
	}

	const found = PLACE.exec(first);

	if (!found) {
		return null;
	}

	return { file: found[1], offset: found[2].replace(/^0+(?=.)/, '') };
}

// A stack line's places: an array of places, or null when any word of it is no place (a pair "? 0x.." counts as one) or there are more than MOST_PLACES
function readStack(words) {
	const parts = words.trim().split(' ');
	const places = [];

	for (let i = 0; i < parts.length; i++) {
		if (parts[i] === '?') {
			const place = readPlace('?', parts[i + 1]);

			if (!place) {
				return null;
			}

			places.push(place);
			i++;
		} else {
			const place = readPlace(parts[i]);

			if (!place) {
				return null;
			}

			places.push(place);
		}
	}

	return (places.length >= 1 && places.length <= MOST_PLACES) ? places : null;
}

// The records of a log's text: {records: [{line, signal, number, at, address, stack, build, level, screen}], said: [one line each for a line it did not use]}
function parseRecords(text) {
	const records = [];
	const said = [];
	let current = null;
	const lines = String(text).split('\n');

	for (let n = 0; n < lines.length; n++) {
		const line = lines[n].endsWith('\r') ? lines[n].slice(0, -1) : lines[n];

		if (!line.startsWith('crash: ')) {
			continue;
		}

		let found;

		if ((found = CODE_LINE.exec(line))) {
			const [word, ...rest] = found[3].split(' ');
			const at = readPlace(word, rest[0]);

			if (!at) {
				said.push(`line ${n + 1}: the place of the crash is no place: ${tame(line)}`);
				current = null;
				continue;
			}

			if (records.length >= MOST_RECORDS) {
				said.push(`line ${n + 1}: more than ${MOST_RECORDS} records: the rest are not read`);
				break;
			}

			current = { line: n + 1, signal: found[1], number: Number(found[2]), at, address: found[4], stack: null, placesMayBeWrong: false, build: null, level: null, screen: null };
			records.push(current);
		} else if ((found = STACK_LINE.exec(line))) {
			const places = readStack(found[1]);

			if (!current || current.stack) {
				said.push(`line ${n + 1}: a stack line with no crash line before it, or a second one: not used`);
			} else if (!places) {
				said.push(`line ${n + 1}: the stack line holds a word that is no place, or more than ${MOST_PLACES} places: ${tame(line)}`);
			} else {
				current.stack = places;
			}
		} else if (WRONG_LINE.test(line)) {
			if (current && !current.placesMayBeWrong) {
				current.placesMayBeWrong = true;
			} else {
				said.push(`line ${n + 1}: a "places may be wrong" line with no crash line before it, or a second one: not used`);
			}
		} else if ((found = BUILD_LINE.exec(line))) {
			if (current && current.build === null) {
				current.build = tame(found[1]);
			} else {
				said.push(`line ${n + 1}: a build line with no crash line before it, or a second one: not used`);
			}
		} else if ((found = LEVEL_LINE.exec(line))) {
			if (current && current.level === null) {
				current.level = tame(found[1]);
				current.screen = tame(found[2]);
			} else {
				said.push(`line ${n + 1}: a level line with no crash line before it, or a second one: not used`);
			}
		} else {
			said.push(`line ${n + 1}: not a crash line this tool knows: ${tame(line)}`);
		}
	}

	return { records, said };
}


// The places of a record that live in the program itself (the only ones a file of ours can name): {place, asked} in stack order, the crashing instruction first. A caller's place is a RETURN
// address, so it is asked one byte before.
function programPlaces(record) {
	const places = [];

	if (!record.stack) {
		return places;
	}

	record.stack.forEach((place, index) => {
		if (place.unknown || place.file !== PROGRAM) {
			return;
		}

		let offset = BigInt('0x' + place.offset);

		if (index > 0 && offset > 0n) {
			offset -= 1n;
		}

		places.push({ index, place, asked: '0x' + offset.toString(16).toUpperCase() });
	});

	return places;
}

function describe(place) {
	return place.unknown ? `? ${place.unknown}` : `${place.file}+${place.offset}`;
}

// The record as lines of words; `names` (an array, one per place of the stack, each a string or null) says what addr2line gave, when it was given
function reportLines(record, names) {
	const out = [];

	out.push(`Record at log line ${record.line}: ${record.signal} (${record.number}) at ${describe(record.at)}, address ${record.address}`);
	out.push(`  build: ${record.build === null ? '(no build line)' : record.build}`);

	if (record.placesMayBeWrong) {
		out.push('  NOTE: the places may be wrong: the list of mappings the program read was cut');
	}

	out.push(`  open level: ${record.level === null ? '(no level line)' : record.level}, screen: ${record.screen === null ? '(none)' : record.screen}`);

	if (!record.stack) {
		out.push('  (no stack line)');
		return out;
	}

	out.push('  the stack, the crashing instruction first:');

	record.stack.forEach((place, index) => {
		let words = '';

		if (place.unknown) {
			words = 'an address in nothing that is loaded';
		} else if (place.file !== PROGRAM) {
			words = 'a library of the system: no file of ours covers it';
		} else if (names && names[index]) {
			words = names[index];
		} else if (names) {
			words = '(addr2line knows no name for it)';
		}

		out.push(`   #${String(index).padEnd(2)} ${describe(place).padEnd(28)} ${words}`.trimEnd());
	});

	return out;
}

// What to run, for one record: the one addr2line command, or null when it has no place of the program
function commandFor(record) {
	const asked = programPlaces(record).map((p) => p.asked);

	return asked.length ? `addr2line -f -C -e <${PROGRAM}, or its .debug file> ${asked.join(' ')}` : null;
}

// One place's words from addr2line's two lines: "function  file:line", or null. The folder part of a path is cut (it is the build machine's), every letter outside printable ASCII is a "?".
function nameFrom(functionLine, whereLine) {
	const name = tame(functionLine || '', 160);
	const where = tame((whereLine || '').replace(/ \(discriminator [0-9]+\)$/, ''), 200);
	const unknownName = name === '??' || name === '';
	const unknownWhere = where.startsWith('??') || where === '';

	if (unknownName && unknownWhere) {
		return null;
	}

	const short = unknownWhere ? '' : where.replace(/^.*\//, '');

	return unknownName ? short : (short ? `${name}  ${short}` : name);
}

// The names of every record's program places from addr2line's output (two lines a place, the records' places in order): an array a record, each indexed by the place's index in the stack, or
// null with the words why when the output does not fit the places
function pairNames(records, addr2lineText) {
	const rows = String(addr2lineText).split('\n');

	if (rows.length && rows[rows.length - 1] === '') {
		rows.pop();
	}

	let want = 0;

	for (const record of records) {
		want += programPlaces(record).length;
	}

	if (rows.length !== want * 2) {
		return { why: `addr2line's output has ${rows.length} lines, and the ${want} places of the program need ${want * 2}: it is not the output of the commands of mode 1, run in order` };
	}

	let at = 0;
	const all = [];

	for (const record of records) {
		const names = [];

		for (const item of programPlaces(record)) {
			names[item.index] = nameFrom(rows[at], rows[at + 1]);
			at += 2;
		}

		all.push(names);
	}

	return { all };
}

const SEPARATOR = '--- addr2line';

// The whole tool, as a function of what came on standard input and the words of the command line: { code, out: [lines for stdout], err: [lines for stderr] }
function run(argv, input) {
	const out = [];
	const err = [];
	let names = false;

	for (const word of argv) {
		if (word === '--names' && !names) {
			names = true;
		} else {
			err.push('crash-lines: use: node tools/crash-lines.js < avp_log.txt   or   { cat avp_log.txt; echo \'--- addr2line\'; ...addr2line output...; } | node tools/crash-lines.js --names');
			return { code: 2, out, err };
		}
	}

	let logText = String(input);
	let addrText = '';

	if (names) {
		const lines = logText.split('\n');
		const at = lines.findIndex((l) => l === SEPARATOR || l === SEPARATOR + '\r');

		if (at < 0) {
			err.push(`crash-lines: --names needs the log, then a line of exactly "${SEPARATOR}", then addr2line's output`);
			return { code: 2, out, err };
		}

		logText = lines.slice(0, at).join('\n');
		addrText = lines.slice(at + 1).join('\n').replace(/\r/g, '');
	}

	const { records, said } = parseRecords(logText);

	for (const line of said) {
		err.push(`crash-lines: ${line}`);
	}

	if (records.length === 0) {
		err.push('crash-lines: no crash record in this input');
		return { code: 1, out, err };
	}

	let paired = null;

	if (names) {
		paired = pairNames(records, addrText);

		if (paired.why) {
			err.push(`crash-lines: ${paired.why}`);
			return { code: 1, out, err };
		}
	}

	records.forEach((record, index) => {
		for (const line of reportLines(record, paired ? paired.all[index] : null)) {
			out.push(line);
		}

		if (!names) {
			const command = commandFor(record);

			out.push(command ? `  to name the places of the program, run: ${command}` : '  (no place of the program in this record)');
		}
	});

	return { code: 0, out, err };
}

// Standard input, at most MOST_LOG_BYTES (+1, to see that it is more): the one thing this tool reads
function readStandardInput() {
	const chunks = [];
	let have = 0;
	const buffer = Buffer.alloc(65536);

	for (;;) {
		let got;

		try {
			got = fs.readSync(0, buffer, 0, buffer.length, null);
		} catch (error) {
			if (error && error.code === 'EAGAIN') {
				continue;
			}

			if (error && error.code === 'EOF') {
				break;
			}

			throw error;
		}

		if (got === 0) {
			break;
		}

		have += got;

		if (have > MOST_LOG_BYTES) {
			return null;
		}

		chunks.push(Buffer.from(buffer.subarray(0, got)));
	}

	return Buffer.concat(chunks).toString('latin1');
}

module.exports = { parseRecords, readStack, tame, programPlaces, commandFor, nameFrom, pairNames, reportLines, run };

if (require.main === module) {
	const text = readStandardInput();

	if (text === null) {
		console.error(`crash-lines: more than ${MOST_LOG_BYTES} bytes on standard input: nothing is read`);
		process.exitCode = 1;
	} else {
		const result = run(process.argv.slice(2), text);

		result.out.forEach((l) => console.log(l));
		result.err.forEach((l) => console.error(l));
		process.exitCode = result.code;
	}
}
