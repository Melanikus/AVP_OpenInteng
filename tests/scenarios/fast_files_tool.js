// fast_files_tool.js: the test tool of the Fast Files scenes (openinteng/engine/files/fast_files.h; written 2026-12-18 for AVP_OpenInteng). It makes the data copy's packs and loose files a scene
// needs and checks what the editor wrote. It reads and writes ONLY below the folder it runs IN, the run's private data copy, never the game's: a scene starts it as
//   cmd /c cd /d "{datadir}" && node "{scenariodir}fast_files_tool.js" ...   (as water-surface/make-water-level.js), and no folder is taken from its command line or
// the environment (changed 2026-12-19: the data folder was the second word of the command line).
//   node fast_files_tool.js setup <mode>
//       mode "isolate": the stock Tex*.FFL packs moved to fastfile\held\ (the editor does not scan that folder), so "All maps" has only the test packs below
//       mode "tests":   TexTestA.FFL, TexTestB.FFL (a path in both, other bytes and other capitals and slashes), TexHostile.FFL (a '..' name, a member past its pack's end, a
//                       picture the reader refuses, one fine), TexJunk.FFL (no pack), and ONE loose file graphics\FastTest\b.RIM with other bytes (a community pack's)
//       mode "badloose": ONE MORE LOOSE FILE, graphics\FastTest\d.RIM, that is no picture at all (the reader refuses it): d then meets TexTestB's d as a conflict whose left side has no
//                       picture to show
//       mode "room":    the data copy's disk has more than the 20 GB Fast Files keeps free, with 300 MB over, or it says so and exits 1 (the editor refuses to write below its floor, so a
//                       scene that writes real pictures on a disk near that floor would fail for that reason alone: this names the reason first)
//   node fast_files_tool.js check <what> [args...]   exit 0 when it holds, 1 (with a line saying what) when not
//       left | right | rename | overwrite | cancel : the end state of the two conflicts (a, b) for that way of answering
//       plain   : the three unconflicted pictures and none of the refused, no temp file, nothing outside graphics\
//       png     : a PNG (a signature and an IHDR) beside each RIM written
//       nolooks : while a conflict window is up, no copy for looking at a picture is in the data folder, and none is left in the temporary folder
//       all <n> : every picture of every pack in fastfile\ (graphics\...RIM names that pass) is loose, byte for byte; n is how many there must be
const fs = require('fs');
const path = require('path');

const [mode, what, ...rest] = process.argv.slice(2);
const datadir = process.cwd();   // the folder it runs in (the head says why)

function fail(why) {
  console.log('FAILED: ' + why);
  process.exit(1);
}

function packMembers(file) {
  const d = fs.readFileSync(file);
  if (d.toString('latin1', 0, 4) !== 'RFFL' || d.readUInt32LE(4) !== 0) return null;
  const n = d.readUInt32LE(8), hb = d.readUInt32LE(12);
  const members = [];
  let o = 20;
  for (let i = 0; i < n && o + 9 <= 20 + hb; i++) {
    const off = d.readUInt32LE(o), len = d.readUInt32LE(o + 4);
    o += 8;
    let e = o;
    while (e < d.length && d[e]) e++;
    const name = d.toString('latin1', o, e);
    o += (e - o + 4) & ~3;
    if (20 + hb + off + len <= d.length) members.push({ name, bytes: d.subarray(20 + hb + off, 20 + hb + off + len) });
  }
  return members;
}

function makePack(entries) {
  const heading = [];
  const data = [];
  let used = 0;
  const u32 = (v) => { const b = Buffer.alloc(4); b.writeUInt32LE(v >>> 0); return b; };
  for (const e of entries) {
    heading.push(u32(used), u32(e.length === undefined ? e.bytes.length : e.length));
    const name = Buffer.from(e.name, 'latin1');
    const block = (name.length + 4) & ~3;
    heading.push(name, Buffer.alloc(block - name.length));
    const padded = (e.bytes.length + 3) & ~3;
    data.push(e.bytes, Buffer.alloc(padded - e.bytes.length));
    used += (e.length === undefined ? padded : e.bytes.length ? padded : 0);
  }
  const head = Buffer.concat(heading), body = Buffer.concat(data);
  return Buffer.concat([Buffer.from('RFFL'), u32(0), u32(entries.length), u32(head.length), u32(body.length), head, body]);
}

// A RIM whose colour table (the CMAP part, at byte 80 in the stock ones) holds all 256 colours: it can be made one flat colour
function tintable(bytes) {
  return bytes.length > 100 && bytes.toString('latin1', 80, 84) === 'CMAP' && bytes.readUInt32BE(84) === 768;
}

// the same picture with every colour of its table one colour: a flat picture of that colour, whatever the pixels say (the pixels are only table numbers)
function tint(bytes, rgb) {
  const out = Buffer.from(bytes);
  for (let i = 0; i < 256; i++) {
    out[88 + i * 3] = rgb[0];
    out[89 + i * 3] = rgb[1];
    out[90 + i * 3] = rgb[2];
  }
  return out;
}

// a few small real pictures, from the stock packs, different from each other
function realRims(dir, count) {
  const out = [];
  const seen = new Set();
  for (const f of fs.readdirSync(dir).filter((n) => /^Tex\d+\.FFL$/i.test(n)).sort()) {
    const members = packMembers(path.join(dir, f)) || [];
    for (const m of members) {
      const key = m.bytes.toString('hex');
      if (/\.rim$/i.test(m.name) && m.bytes.length < 40000 && m.bytes.length > 100 && !seen.has(key) && tintable(m.bytes)) {
        seen.add(key);
        out.push(m.bytes);
        if (out.length === count) return out;
      }
    }
  }
  fail('not enough real pictures in the packs');
}

const ff = path.join(datadir, 'fastfile');
const gfx = path.join(datadir, 'graphics');

if (mode === 'setup') {
  if (!fs.existsSync(ff)) fail('no fastfile folder in ' + datadir);
  if (what === 'room') {
    const s = fs.statfsSync(datadir);
    const freeMb = Math.floor((Number(s.bavail) * Number(s.bsize)) / 1048576);
    if (freeMb < 20480 + 300) fail('only ' + freeMb + ' MB free on this disk: Fast Files keeps 20 GB (20480 MB) free and this scene needs 300 MB over that; free some space and run it again');
    console.log('room: ' + freeMb + ' MB free');
    process.exit(0);
  }
  if (what === 'badloose') {
    fs.mkdirSync(path.join(gfx, 'FastTest'), { recursive: true });
    fs.writeFileSync(path.join(gfx, 'FastTest', 'd.RIM'), Buffer.from('this loose file is no picture at all'));
    process.exit(0);
  }
  if (what === 'isolate' || what === 'tests') {
    const r = what === 'tests' ? realRims(ff, 6) : null;
    if (r) {
      // the two sides of conflict a (TexTestA's a, TexTestB's a) red and green; of conflict b (the loose b, TexTestA's b) blue and yellow
      r[0] = tint(r[0], [255, 0, 0]);
      r[3] = tint(r[3], [0, 255, 0]);
      r[5] = tint(r[5], [0, 0, 255]);
      r[1] = tint(r[1], [255, 255, 0]);
    }
    if (what === 'isolate') {
      const held = path.join(ff, 'held');
      fs.mkdirSync(held, { recursive: true });
      for (const f of fs.readdirSync(ff).filter((n) => /^Tex\d+\.FFL$/i.test(n))) fs.renameSync(path.join(ff, f), path.join(held, f));
    }
    if (what === 'tests') {
      fs.writeFileSync(path.join(ff, 'TexTestA.FFL'), makePack([
        { name: 'graphics\\FastTest\\a.RIM', bytes: r[0] }, { name: 'graphics\\FastTest\\b.RIM', bytes: r[1] }, { name: 'graphics\\FastTest\\Sub\\c.RIM', bytes: r[2] }]));
      fs.writeFileSync(path.join(ff, 'TexTestB.FFL'), makePack([
        { name: 'GRAPHICS/FASTTEST/A.rim', bytes: r[3] }, { name: 'graphics\\FastTest\\d.RIM', bytes: r[4] }]));
      fs.writeFileSync(path.join(ff, 'TexHostile.FFL'), makePack([
        { name: 'graphics\\..\\..\\escaped.RIM', bytes: r[0] },
        { name: 'graphics\\FastTest\\past.RIM', bytes: r[1], length: 900000 },
        { name: 'graphics\\FastTest\\broken.RIM', bytes: Buffer.from('this is not a picture at all, the reader says no') },
        { name: 'graphics\\FastTest\\fine.RIM', bytes: r[1] }]));
      fs.writeFileSync(path.join(ff, 'TexJunk.FFL'), 'these words are no fast file');
      fs.mkdirSync(path.join(gfx, 'FastTest'), { recursive: true });
      fs.writeFileSync(path.join(gfx, 'FastTest', 'b.RIM'), r[5]);
      // the six real pictures, kept where the checks can read them
      fs.mkdirSync(path.join(datadir, 'fast_files_expect'), { recursive: true });
      r.forEach((b, i) => fs.writeFileSync(path.join(datadir, 'fast_files_expect', 'r' + (i + 1) + '.bin'), b));
    }
    process.exit(0);
  }
  fail('setup: isolate or tests');
}

if (mode === 'check') {
  const R = (i) => fs.readFileSync(path.join(datadir, 'fast_files_expect', 'r' + i + '.bin'));
  const file = (...parts) => path.join(gfx, 'FastTest', ...parts);
  const read = (p) => (fs.existsSync(p) && fs.statSync(p).isFile() ? fs.readFileSync(p) : null);
  const same = (p, b, why) => { const x = read(p); if (!x || !x.equals(b)) fail(why + ' (' + path.relative(datadir, p) + (x ? ' holds other bytes' : ' is not there') + ')'); };
  const listAll = (dir, out = []) => { if (!fs.existsSync(dir)) return out; for (const e of fs.readdirSync(dir, { withFileTypes: true })) { const p = path.join(dir, e.name); if (e.isDirectory()) listAll(p, out); else out.push(p); } return out; };
  const noTemps = () => { const t = listAll(datadir).filter((p) => /\.(part|look)-\d/.test(p)); if (t.length) fail('a temp file is left: ' + t[0]); };
  const baks = (name) => listAll(path.join(gfx, 'FastTest')).filter((p) => path.basename(p).startsWith(name + '.bak-'));
  const outside = () => { for (const p of listAll(path.dirname(datadir)).concat(listAll(datadir))) if (/escaped\.rim$/i.test(p)) fail('escaped.RIM was made: ' + p); };

  if (['left', 'right', 'rename', 'overwrite', 'cancel', 'plain'].includes(what)) {
    noTemps();
    outside();
    // unconflicted, in every way of answering but cancel
    if (what !== 'cancel') {
      same(file('Sub', 'c.RIM'), R(3), 'c');
      same(file('d.RIM'), R(5), 'd');
      same(file('fine.RIM'), R(2), 'fine');
    }
    if (read(file('broken.RIM')) || read(file('past.RIM'))) fail('a refused picture was written');
    if (what === 'left') { same(file('a.RIM'), R(1), 'a: the first pack\'s'); same(file('b.RIM'), R(6), 'b: the loose file kept'); if (baks('b.RIM').length) fail('a .bak was made'); }
    if (what === 'right') { same(file('a.RIM'), R(4), 'a: the second pack\'s'); same(file('b.RIM'), R(2), 'b: the pack\'s'); const b = baks('b.RIM'); if (b.length !== 1 || !fs.readFileSync(b[0]).equals(R(6))) fail('b.bak-<stamp> must hold the loose bytes'); }
    if (what === 'rename') { same(file('a.RIM'), R(1), 'a'); same(file('a_2.RIM'), R(4), 'a_2'); same(file('b.RIM'), R(6), 'b: the loose file kept'); same(file('b_2.RIM'), R(2), 'b_2'); }
    if (what === 'overwrite') { same(file('a.RIM'), R(4), 'a: the second pack\'s'); same(file('b.RIM'), R(2), 'b: the pack\'s'); const b = baks('b.RIM'); if (b.length !== 1 || !fs.readFileSync(b[0]).equals(R(6))) fail('b.bak-<stamp> must hold the loose bytes'); }
    if (what === 'cancel') { same(file('b.RIM'), R(6), 'b: the loose file as it was'); if (read(file('a.RIM'))) fail('a was written though the run was cancelled'); if (read(file('Sub', 'c.RIM'))) fail('c was written after the cancel'); }
    if (what === 'plain') { same(file('a.RIM'), R(1), 'a'); }
    console.log('ok ' + what);
    process.exit(0);
  }

  if (what === 'nolooks') {
    // while a conflict window is up: no copy for looking at a picture is in the game's data folder, and none is left in the temporary folder (the editor makes them there, and deletes them)
    const l = listAll(datadir).filter((p) => /\.look-/i.test(p) || /(left|right)-\d+\.RIM$/i.test(p));
    if (l.length) fail('a look copy is in the game\'s folder: ' + l[0]);
    const tmp = require('os').tmpdir();
    for (const e of fs.readdirSync(tmp, { withFileTypes: true })) {
      if (e.isDirectory() && /^AvPxFastFilesLook-/.test(e.name) && listAll(path.join(tmp, e.name)).length) fail('a look copy is left in the temporary folder: ' + e.name);
    }
    console.log('ok nolooks');
    process.exit(0);
  }

  if (what === 'nopicture') {
    noTemps();
    outside();
    same(file('a.RIM'), R(1), 'a: the first pack\'s');
    same(file('b.RIM'), R(6), 'b: the loose file kept');
    same(file('Sub', 'c.RIM'), R(3), 'c');
    same(file('fine.RIM'), R(2), 'fine');
    same(file('d.RIM'), R(5), 'd: the pack\'s took the place of the loose file that is no picture');
    const k = baks('d.RIM');
    if (k.length !== 1 || k[0] === undefined || fs.readFileSync(k[0]).toString('latin1') !== 'this loose file is no picture at all') fail('d.RIM.bak-<stamp> must hold the loose file that was there');
    console.log('ok nopicture');
    process.exit(0);
  }

  if (what === 'png') {
    for (const p of listAll(gfx).filter((q) => /\.rim$/i.test(q) && !/b\.RIM$/.test(q))) {
      const png = read(p.replace(/\.rim$/i, '.png'));
      if (!png || png.toString('latin1', 1, 4) !== 'PNG' || png.toString('latin1', 12, 16) !== 'IHDR') fail('no PNG beside ' + path.relative(datadir, p));
    }
    console.log('ok png');
    process.exit(0);
  }

  if (what === 'count') {
    // exactly n pictures are loose below graphics\, each the pack's own bytes
    const want = parseInt(rest[0], 10);
    const loose = listAll(gfx).filter((p) => /\.rim$/i.test(p));
    if (loose.length !== want) fail(loose.length + ' pictures are loose, ' + want + ' were to be');
    const packs = new Map();
    for (const f of fs.readdirSync(ff).filter((x) => /\.ffl$/i.test(x)).sort()) { for (const m of packMembers(path.join(ff, f)) || []) { const k = m.name.toLowerCase().replace(/\\/g, '/'); if (!packs.has(k)) packs.set(k, m.bytes); } }
    for (const p of loose) { const k = path.relative(datadir, p).toLowerCase().replace(/\\/g, '/'); const b = packs.get(k); if (!b || !b.equals(fs.readFileSync(p))) fail('not the pack\'s bytes: ' + k); }
    noTemps();
    console.log('ok count ' + loose.length);
    process.exit(0);
  }

  if (what === 'all') {
    const need = parseInt(rest[0], 10);
    noTemps();
    let n = 0;
    const seen = new Set();
    for (const f of fs.readdirSync(ff).filter((x) => /\.ffl$/i.test(x)).sort()) {
      const members = packMembers(path.join(ff, f));
      if (!members) continue;
      for (const m of members) {
        if (!/^graphics[\\/]/i.test(m.name) || !/\.rim$/i.test(m.name) || /\.\./.test(m.name)) continue;
        const key = m.name.toLowerCase().replace(/\\/g, '/');
        if (seen.has(key)) continue;
        seen.add(key);
        const p = path.join(datadir, ...m.name.split(/[\\/]/));
        const x = read(p);
        if (!x || !x.equals(m.bytes)) fail('not there, or other bytes: ' + m.name);
        n++;
      }
    }
    if (need && n !== need) fail(n + ' pictures are there, ' + need + ' were to be');
    console.log('ok all ' + n);
    process.exit(0);
  }
}

fail('usage: setup <datadir> isolate|tests | check <datadir> left|right|rename|overwrite|cancel|plain|png|all <n>');
