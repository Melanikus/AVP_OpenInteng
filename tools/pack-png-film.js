#!/usr/bin/env node
// pack-png-film.js: makes a PNG FILM (the test build's video, openinteng/platform/linux/stand-ins/video_decode_pngfilm.cpp) from a folder of numbered PNG pictures. Written 2026-12-20 for AVP_OpenInteng.
//
//   node tools/pack-png-film.js <folder of PNGs> <film file to make> [pictures a second, 15] [raw sound file: 16-bit signed little-endian mono at 22,050 Hz]
//
// The folder's pictures are taken in the order of the number in their name (frame0001.png, frame2.png, 3.png ...): a name must be letters, digits, dot, dash or underscore and end in .png, a
// number must be in it, and no two may have the same number. A link, a folder or anything that is not a plain file is refused. All pictures must be PNG files (the 8 bytes a PNG starts with),
// and the film must stay within what the editor takes (video_decode_pngfilm.cpp). The film is written to a new file (never over one) and the editor is a hostile reader of it anyway: this tool only
// makes one honestly. No dependency but Node's own.
"use strict";
const fs = require("fs");
const path = require("path");

function fail(words) { console.error("pack-png-film: " + words); process.exit(1); }

const [, , folder, out, rateText, soundFile] = process.argv;

if (!folder || !out) { fail("usage: node tools/pack-png-film.js <folder of PNGs> <film file to make> [pictures a second] [raw sound file]"); }

const rate = rateText === undefined ? 15 : Number(rateText);

if (!Number.isInteger(rate) || rate < 1 || rate > 120) { fail("the rate is a whole number of pictures a second, 1 to 120"); }

if (fs.existsSync(out)) { fail(out + " is there already: a film is never written over a file"); }

const mostFrames = 200000;
const names = [];

for (const entry of fs.readdirSync(folder)) {
  if (!/^[A-Za-z0-9._-]+\.png$/i.test(entry)) { continue; }

  const kind = fs.lstatSync(path.join(folder, entry));

  if (!kind.isFile()) { fail(entry + " is not a plain file (a link or a folder is not taken)"); }

  const number = entry.match(/(\d+)(?=[^\d]*\.png$)/i);

  if (!number) { fail(entry + " has no number in its name"); }

  names.push({ entry, number: parseInt(number[1], 10) });
}

names.sort((a, b) => a.number - b.number);

for (let i = 1; i < names.length; i++) {
  if (names[i].number === names[i - 1].number) { fail(names[i].entry + " and " + names[i - 1].entry + " have the same number"); }
}

if (names.length < 1 || names.length > mostFrames) { fail("the folder holds " + names.length + " pictures; 1 to " + mostFrames + " are taken"); }

const pictures = names.map((n) => {
  const bytes = fs.readFileSync(path.join(folder, n.entry));

  if (bytes.length < 8 || bytes.compare(Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]), 0, 8, 0, 8) !== 0) { fail(n.entry + " is not a PNG file"); }

  return bytes;
});

let sound = Buffer.alloc(0);

if (soundFile) {
  const kind = fs.lstatSync(soundFile);

  if (!kind.isFile()) { fail(soundFile + " is not a plain file"); }

  sound = fs.readFileSync(soundFile);

  if (sound.length % 2 !== 0) { fail("the sound file holds half a sample: its size is not even"); }
}

const header = Buffer.alloc(20);

header.write("PNGF", 0, "latin1");
header[4] = 1;
header.writeUInt32LE(pictures.length, 8);
header.writeUInt32LE(rate, 12);
header.writeUInt32LE(sound.length / 2, 16);

const parts = [header];

for (const picture of pictures) {
  const length = Buffer.alloc(4);

  length.writeUInt32LE(picture.length, 0);
  parts.push(length, picture);
}

parts.push(sound);
fs.writeFileSync(out, Buffer.concat(parts), { flag: "wx" });
console.log("pack-png-film: " + out + ": " + pictures.length + " pictures at " + rate + " a second" + (sound.length ? ", " + sound.length / 2 + " samples of sound" : ", no sound"));
