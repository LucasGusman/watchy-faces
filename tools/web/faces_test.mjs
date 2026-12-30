// Checks that app/faces.wasm draws exactly what the PC previews show, so the page never previews an old face.
// Run tools/preview/preview.py first, then: node tools/web/faces_test.mjs
import assert from 'node:assert/strict';
import { readFileSync, readdirSync } from 'node:fs';
import { loadFaces, faceNames, drawFace } from '../../app/faces.js';

await loadFaces(readFileSync(new URL('../../app/faces.wasm', import.meta.url)));
const out = new URL('../preview/out/', import.meta.url);
const photo = new Uint8Array(5008);
photo.set([0x57, 0x46, 1, 2, 0x64, 0xA0, 1, 0]);
for (let y = 0; y < 200; y++) for (let x = 0; x < 200; x++)
  if (Math.trunc(((x - 100) ** 2 + (y - 80) ** 2) / 400) % 2) photo[8 + y * 25 + (x >> 3)] |= 0x80 >> (x & 7);
const scenes = {  // the same as in tools/preview/preview.cpp
  midnight: { utc: 1798779600, battery: 100, tzMinutes: -300 },
  noon_june: { utc: 1813593600, battery: 55, steps: 8421, launchUtc: 1813593600 + 187980, launchName: 'Starliner-1', tzMinutes: -240, photo, wifi: true },
  long_date: { utc: 1821660480, battery: 4, steps: 123456, launchUtc: 1821660480 + 60, launchName: 'Falcon 9 Block 5 | Starlink Group 10-42 extra long', tzMinutes: -240, photo },
  after_launch: { utc: 1798520340, battery: 0, steps: 9, launchUtc: 1798520340 - 754, launchName: 'Atlas V N22', tzMinutes: -300, photo, wifi: true },
};
const drawn = readdirSync(out).filter(f => /^midnight_light_\d+\.pbm$/.test(f)).length - 1;  // the last one is the details screen
assert.equal(faceNames.length, drawn, 'faces.wasm has a different number of faces. Run tools/web/build.py.');
const old = new Set();
for (const [scene, d] of Object.entries(scenes)) for (const dark of [false, true]) faceNames.forEach((name, i) => {
  const want = readFileSync(new URL(`${scene}_${dark ? 'dark' : 'light'}_${i}.pbm`, out)).subarray(-5000).map(b => ~b & 255);
  if (Buffer.compare(want, Buffer.from(drawFace(name, { ...d, dark, now: new Date(d.utc * 1000) })))) old.add(`${name} (${scene})`);
});
assert.equal(old.size, 0, `faces.wasm differs for ${[...old].join(', ')}. Run tools/web/build.py.`);
console.log('Page previews match the faces');
