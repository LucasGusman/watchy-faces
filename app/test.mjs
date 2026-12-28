// Run: node app/test.mjs
import assert from 'node:assert/strict';
import { Watch, KIND, PHOTO_SIZE, toBlackWhite, packPhoto, checkFirmware, nextLaunch, u32 } from './watchy.js';

// Packing: known pixels land in the right bits
const bits = new Uint8Array(40000);
bits[0] = bits[7] = bits[200] = bits[39999] = 1;
const p = packPhoto(bits, { style: 1, x: 90, y: 40, white: true });
assert.equal(p.length, PHOTO_SIZE);
assert.deepEqual([...p.slice(0, 8)], [0x57, 0x46, 1, 1, 90, 40, 1, 0]);
assert.equal(p[8], 0x81); assert.equal(p[8 + 25], 0x80); assert.equal(p[5007], 0x01);
assert.equal(p.slice(8).reduce((n, b) => n + b.toString(2).replaceAll('0', '').length, 0), 4);
// Dithering keeps average brightness
for (const level of [0, 64, 128, 200, 255]) {
  const mean = toBlackWhite(new Uint8Array(40000).fill(level)).reduce((a, b) => a + b) / 40000 * 255;
  assert.ok(Math.abs(mean - level) < 4, `level ${level} gave ${mean}`);
}
assert.deepEqual(u32(4000000000), [0, 0x28, 0x6B, 0xEE]);

// A pretend watch that follows the same rules as sync.cpp
function fakeWatch({ damage = false } = {}) {
  const log = { files: [], cmds: [] }; let tx, listener, authed = false;
  const say = (op, code) => queueMicrotask(() => listener({ target: { value: new DataView(new Uint8Array([op, code, 0, 0, 0, 0]).buffer) } }));
  const chars = {
    2: { async writeValueWithResponse(b) {
      const op = b[0]; log.cmds.push([...b]);
      if (op === 1) { authed = new DataView(b.buffer).getUint32(1, true) === 123456; return say(op, authed ? 0 : 8); }
      if (!authed) return say(op, 1);
      if (op === 0x20) tx = { kind: b[1], size: new DataView(b.buffer).getUint32(2, true), sha: b.slice(6), got: [] };
      if (op === 0x21) {
        if (damage) tx.got[9] ^= 1;
        const sum = new Uint8Array(await crypto.subtle.digest('SHA-256', new Uint8Array(tx.got)));
        const ok = tx.got.length === tx.size && sum.every((v, i) => v === tx.sha[i]);
        if (ok) log.files.push(tx); return say(op, ok ? 0 : 5);
      }
      say(op, 0);
    } },
    3: { async writeValueWithResponse(b) { assert.ok(b.length <= 512); assert.equal(new DataView(b.buffer).getUint32(0, true), tx.got.length); tx.got.push(...b.slice(4)); } },
    4: { addEventListener: (_, f) => listener = f, async startNotifications() {} },
    5: { async readValue() { return new DataView(new TextEncoder().encode('{"face":0,"battery":80,"faces":["A"]}').buffer); } },
  };
  const service = { async getCharacteristic(u) { return chars[u[7]]; } };
  const device = { addEventListener() {}, gatt: { connected: true, async connect() { return { async getPrimaryService() { return service; } }; } } };
  return { log, bluetooth: { async requestDevice() { return device; } } };
}
const f = fakeWatch(), w = new Watch();
await w.connect(f.bluetooth);
await assert.rejects(w.setFace(0), /code first/);
await assert.rejects(w.auth('111111'), /Wrong code/);
await w.auth('123456');
assert.equal((await w.info()).battery, 80);
await w.send(KIND.PHOTO, p);
assert.deepEqual(new Uint8Array(f.log.files[0].got), p);
for (const size of [1024, 5120, 500 * 7]) {  // includes exact multiples of 512
  await w.send(KIND.FIRMWARE, new Uint8Array(size).fill(0xE9)); assert.equal(f.log.files.at(-1).got.length, size);
}
await w.setLaunch(new Date(1798779600000), 'Ünïcode | test'); assert.ok(f.log.cmds.at(-1).slice(5).every(c => c >= 32 && c < 127));
await w.setTime(); const c = f.log.cmds.at(-1), tz = new Int16Array(new Uint8Array(c.slice(5, 7)).buffer)[0];
assert.equal(tz, 0 - new Date().getTimezoneOffset());  // "0 -" because -0 is not 0 in UTC
const bad = fakeWatch({ damage: true }), w2 = new Watch(); await w2.connect(bad.bluetooth); await w2.auth('123456');
await assert.rejects(w2.send(KIND.PHOTO, p), /damaged/);
assert.throws(() => checkFirmware(new Uint8Array(5000)), /firmware.bin/);
const s3 = new Uint8Array(5000); s3[0] = 0xE9; s3[12] = 9; assert.throws(() => checkFirmware(s3), /different chip/);
// Vague dates are skipped
const later = new Date(Date.now() + 9e7).toISOString();
const l = await nextLaunch(async () => ({ ok: true, status: 200, json: async () => ({ results: [
  { name: 'vague', net: later, net_precision: { id: 7 } }, { name: 'firm', net: later, net_precision: { id: 1 } }] }) }));
assert.equal(l.name, 'firm');
console.log('All app tests passed');
