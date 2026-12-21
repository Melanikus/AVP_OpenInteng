// projects/linux/make-sources.js: writes projects/linux/oi_sources.cmake, the lists of compile units of the Linux editor, from projects/windows/AVP_OpenInteng.vcxproj (the Windows build) and from the game's own
// lists (avpx/cmake/avp_sources.cmake). Run from the top of the repository:  node projects/linux/make-sources.js
//   node projects/linux/make-sources.js --check   writes nothing: says whether projects/linux/oi_sources.cmake is what this tool makes now, byte for byte (the Linux job runs it)
// Written 2026-12-19 for the Open Inteng Linux proof of concept (CMake build of the editor, piece F of the Open Inteng beta.0 plan).
//
// WHAT IT SORTS. The project names 423 source files of the editor's own (openinteng/) and 316 of the game's (avpx/avpx/). The editor's own go to the Linux build as they are, unless
// projects/linux/windows_only.txt names one: that file is Windows' own (a picture read through Windows Imaging, a video through Media Foundation ...) and a file of openinteng/platform/linux/stand-ins/ takes its place.
// Of the game's, the ones the game's Linux build also compiles (its AVP_SOURCES_PORTABLE) go in; the rest is Windows' body of a platform interface or Direct3D, which the game's Linux
// parts replace (AVP_SOURCES_POSIX, AVP_SOURCES_WINDOW_X11, AVP_SOURCES_RENDERER_START, AVP_SOURCES_RENDERER_GL: the CMakeLists.txt takes those from the game's file itself).
const fs = require('fs');
const text = (f) => fs.readFileSync(f, 'utf8').replace(/\r\n/g, '\n');
const project = text('projects/windows/AVP_OpenInteng.vcxproj');
const items = [];
const re = /<ClCompile Include="([^"]+)"([^>]*)>/g;
let m;
while ((m = re.exec(project))) {
	const condition = (m[2].match(/Condition="([^"]*)"/) || [0, ''])[1];
	if (condition.includes("== 'true'")) continue;   // the stock-proof program's own main, not the editor's
	const file = m[1].replace(/\\/g, '/').replace(/^\.\.\/\.\.\//, '');
	if (file.includes('*')) {   // the project names a folder's files with a star (openinteng/engine/edge/generated/*.cpp): each file there
		const folder = file.slice(0, file.lastIndexOf('/'));
		const ending = file.slice(file.lastIndexOf('*') + 1);
		fs.readdirSync(folder).filter(n => n.endsWith(ending)).sort().forEach(n => items.push(folder + '/' + n));
	} else {
		items.push(file);
	}
}
const own = items.filter(f => f.startsWith('openinteng/'));
const gameAll = items.filter(f => f.startsWith('avpx/avpx/')).map(f => f.replace(/^avpx\//, ''));
const lists = {};
const lre = /set\((AVP_SOURCES_[A-Z_0-9]+)\n([\s\S]*?)\n\)/g;
const sources = text('avpx/cmake/avp_sources.cmake');
while ((m = lre.exec(sources))) lists[m[1]] = m[2].split('\n').map(s => s.trim()).filter(s => s && !s.startsWith('#'));
const portable = new Set(lists.AVP_SOURCES_PORTABLE);
const gameIn = gameAll.filter(f => portable.has(f));
const gameOut = gameAll.filter(f => !portable.has(f));
let windowsOnly = [];
if (fs.existsSync('projects/linux/windows_only.txt')) windowsOnly = text('projects/linux/windows_only.txt').split('\n').map(s => s.replace(/#.*/, '').trim()).filter(Boolean);
for (const f of windowsOnly) if (!own.includes(f)) throw new Error('projects/linux/windows_only.txt names ' + f + ', which the project does not compile');
let linuxExtra = [];
if (fs.existsSync('projects/linux/linux_extra.txt')) linuxExtra = text('projects/linux/linux_extra.txt').split('\n').map(s => s.replace(/#.*/, '').trim()).filter(Boolean);
for (const f of linuxExtra) if (!fs.existsSync(f)) throw new Error('projects/linux/linux_extra.txt names ' + f + ', which is not there');
const ownIn = own.filter(f => !windowsOnly.includes(f)).concat(linuxExtra).sort();
const out = [];
out.push('# Written by projects/linux/make-sources.js from projects/windows/AVP_OpenInteng.vcxproj and avpx/cmake/avp_sources.cmake: do not edit by hand, run  node projects/linux/make-sources.js');
out.push('# The editor\'s own compile units for Linux (' + ownIn.length + '; the project names ' + own.length + ', ' + windowsOnly.length + ' are Windows\' own (projects/linux/windows_only.txt) and ' + linuxExtra.length + ' are Linux\' own (projects/linux/linux_extra.txt))');
out.push('set(OI_SOURCES_OWN');
ownIn.forEach(f => out.push('\t' + f));
out.push(')');
out.push('');
out.push('# The game\'s compile units the editor takes that the game\'s Linux build compiles too (' + gameIn.length + ' of the project\'s ' + gameAll.length + ')');
out.push('set(OI_SOURCES_GAME');
gameIn.forEach(f => out.push('\tavpx/' + f));
out.push(')');
out.push('');
out.push('# The game\'s units the project takes that are Windows\' or Direct3D\'s (' + gameOut.length + '): not built on Linux; the game\'s Linux parts stand in for them');
out.push('set(OI_SOURCES_GAME_NOT_ON_LINUX');
gameOut.forEach(f => out.push('\tavpx/' + f));
out.push(')');
const made = out.join('\n') + '\n';
if (process.argv.includes('--check'))
{
	// writes nothing: says whether projects/linux/oi_sources.cmake is what this tool makes now, byte for byte (the Linux job runs it), and ends with 1 when it is not
	const there = fs.existsSync('projects/linux/oi_sources.cmake') ? text('projects/linux/oi_sources.cmake') : '';

	if (there !== made)
	{
		console.error('projects/linux/oi_sources.cmake is not what projects/linux/make-sources.js makes from the Windows project and the game\'s lists: run  node projects/linux/make-sources.js  and commit the file');
		process.exit(1);
	}

	console.log('projects/linux/oi_sources.cmake is what make-sources.js makes');
	process.exit(0);
}

fs.writeFileSync('projects/linux/oi_sources.cmake', made);
console.log('own', ownIn.length, 'of', own.length, '(windows only', windowsOnly.length, ', linux extra', linuxExtra.length, ')', '; game in', gameIn.length, 'out', gameOut.length);
