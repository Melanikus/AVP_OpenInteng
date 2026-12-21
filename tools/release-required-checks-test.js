// release-required-checks-test.js: the test that the release asks for every check a pull request runs. Written 2026-12-20 for AVP_OpenInteng.
//
// WHY: .github/workflows/release.yml refuses to make a release unless every check named in its $required list passed on the commit, and it matches the names
// EXACTLY. A check that is not in that list is never looked at, whatever it says: when the Linux editor job was added to build.yml, its name was not added to the list,
// so a release could be made from a commit whose Linux tests failed or never ran. This test closes that for good: it reads the names of the jobs of build.yml and
// checks.yml (the two workflows that run for every pull request into main and every push to it) and the list in release.yml, and fails when
//   - a job of those two files is not in the list (a check the release would not look at), or
//   - a name in the list is not a job of those two files (a typo, or a job renamed: the release would then never find it and refuse every release).
// A job with a matrix makes a name for each of its values, but ONLY WHEN IT RUNS: a matrix job that is skipped (a push to main whose pull request already ran its code) never expands its name, and
// shows ONE check called by the unexpanded words ("Unit tests (${{ matrix.part }} of 4)"), so a release that asks for "Unit tests (1 of 4)" finds it missing (found 2026-12-21, on the first proven push). So
//   - every name the release asks for is the name of a job with NO matrix in its name (a name that is the same every time), and
//   - a job with a matrix in its name is not asked for itself: a job with a static name and "if: always()" that NEEDS it is (build.yml's "Unit tests" is that job for the four parts).
//
// Use, from the repository's root: node tools/release-required-checks-test.js. It prints "ok" or "FAILED" for each check, as the other tests do, and gives back 1 if any
// failed. It reads three files and writes nothing.
'use strict';

const fs = require('fs');
const path = require('path');

const root = path.join(__dirname, '..');
let failed = 0;

function check(good, what) {
	console.log(`  ${good ? 'ok' : 'FAILED'}  ${what}`);
	failed += good ? 0 : 1;
}

function read(name) {
	return fs.readFileSync(path.join(root, '.github', 'workflows', name), 'utf8').replace(/\r\n/g, '\n');
}

// The names the release asks for: the quoted words after "$required = " on its one line.
function requiredNames(text) {
	const line = text.split('\n').find((l) => /^\s*\$required\s*=/.test(l));

	if (!line) {
		return null;
	}

	const names = [];
	const quoted = /'([^']*)'|"([^"]*)"/g;
	let m;

	while ((m = quoted.exec(line.slice(line.indexOf('=') + 1))) !== null) {
		names.push(m[1] !== undefined ? m[1] : m[2]);
	}

	return names;
}

// The name of every job of a workflow file, a job's own `name:` (four spaces in, under `jobs:`), with a matrix's words made out in turn. A job with no name is named by
// its key, as GitHub does.
function jobNames(text) {
	return jobs(text).flatMap((j) => j.names);
}

// Every job of a workflow file: its key, its raw name, the names it makes, whether its name is made by a matrix, the jobs it needs and whether it has "if: always()"
function jobs(text) {
	const lines = text.split('\n');
	const from = lines.findIndex((l) => /^jobs:\s*$/.test(l));
	const all = [];

	if (from < 0) {
		return all;
	}

	let key = null, jobName = null, matrix = null, needs = [], always = false;
	const finish = () => {
		if (key === null) {
			return;
		}

		const raw = jobName !== null ? jobName : key;
		const names = [];
		const made = /\$\{\{/.test(raw);

		if (/\$\{\{\s*matrix\.(\w+)\s*\}\}/.test(raw) && matrix) {
			const word = /\$\{\{\s*matrix\.(\w+)\s*\}\}/.exec(raw)[1];
			const values = matrix[word];

			for (const v of values || []) {
				names.push(raw.replace(/\$\{\{\s*matrix\.\w+\s*\}\}/g, v));
			}
		} else {
			names.push(raw);
		}

		all.push({ key, raw, names, made, needs, always });
	};

	for (let i = from + 1; i < lines.length; i++) {
		const l = lines[i];
		let m;

		if ((m = /^  ([A-Za-z0-9_-]+):\s*$/.exec(l))) {
			finish();
			key = m[1];
			jobName = null;
			matrix = null;
			needs = [];
			always = false;
		} else if ((m = /^    needs:\s*(.*?)\s*$/.exec(l))) {
			needs = m[1].replace(/^\[|\]$/g, '').split(',').map((s) => s.trim()).filter((s) => s);
		} else if (/^    if:\s*always\(\)\s*$/.test(l)) {
			always = true;
		} else if ((m = /^    name:\s*(.*?)\s*$/.exec(l))) {
			jobName = m[1].replace(/^(['"])(.*)\1$/, '$2');
		} else if ((m = /^        ([A-Za-z0-9_-]+):\s*\[(.*)\]\s*$/.exec(l))) {
			matrix = matrix || {};
			matrix[m[1]] = m[2].split(',').map((s) => s.trim());
		}
	}

	finish();
	return all;
}

const required = requiredNames(read('release.yml'));
check(required !== null && required.length > 0, 'release.yml has a $required list of checks');

const all = [...jobs(read('build.yml')), ...jobs(read('checks.yml'))];
check(all.length >= 8, `build.yml and checks.yml name their jobs (${all.length} found)`);

for (const job of all) {
	if (!job.made) {
		for (const name of job.names) {
			check((required || []).includes(name), `the release asks for the check "${name}"`);
		}

		continue;
	}

	// A name a matrix makes is never asked for: a skipped run of it never expands it. Another job, with a name that is the same every time, that always runs and needs it, is
	const covers = all.filter((other) => !other.made && other.always && other.needs.includes(job.key) && (required || []).includes(other.raw));
	check(covers.length > 0, `the matrix job "${job.raw}" is covered by a job with a fixed name that always runs, needs it and is asked for by the release${covers.length ? ' ("' + covers[0].raw + '")' : ''}`);
}

const staticNames = all.filter((job) => !job.made).map((job) => job.raw);

for (const name of required || []) {
	check(!/\$\{\{/.test(name), `the release's "${name}" has no expression in it`);
	check(staticNames.includes(name), `the release's "${name}" is a job of build.yml or checks.yml, named the same every time`);
}

check(new Set(required || []).size === (required || []).length, 'no check is named twice in the release\'s list');

console.log(failed ? 'SOME CHECKS FAILED' : 'All checks passed');
process.exit(failed ? 1 : 0);
