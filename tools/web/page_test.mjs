// Opens the phone page in a real browser with a pretend watch, tries every feature and takes pictures.
// Needs Playwright. Run: node tools/web/page_test.mjs [font file]   Pictures: tools/web/out/
import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { createServer } from 'node:http';
import { mkdirSync, readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { extname } from 'node:path';
const { chromium } = createRequire(import.meta.url)('playwright');

const app = new URL('../../app/', import.meta.url), out = new URL('./out/', import.meta.url), fontFile = process.argv[2];
mkdirSync(out, { recursive: true });
const fw = Buffer.alloc(6000); fw[0] = 0xE9; fw.write('{"board":"v20","version":"1.1.0"', 900);
const version = (v, test, notes) => ({ version: v, date: '2026-12-29', test, notes, board: 'v20', file: 'firmware/x.bin', size: fw.length, sha256: createHash('sha256').update(fw).digest('hex') });
const versions = [version('1.2.0-beta.1', true, 'Adds Starfield, the face the watch came with.'), version('1.1.0', false, 'Hold Up for dark mode on every face.\nHold Down on Mission Clock for launch details.'), version('1.0.0', false, 'The first version on the watch.')];
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.wasm': 'application/wasm', '.png': 'image/png', '.webmanifest': 'application/manifest+json' };
const server = createServer((q, a) => {
  const path = new URL(q.url, 'http://x').pathname.slice(1) || 'index.html';
  if (path === 'versions.json') return a.end(JSON.stringify(versions));
  if (path === 'firmware/x.bin') return a.end(fw);
  try { const body = readFileSync(new URL(path, app)); a.setHeader('content-type', types[extname(path)] ?? 'text/plain'); a.end(body); } catch { a.statusCode = 404; a.end(); }
}).listen(0, '127.0.0.1');
await new Promise(r => server.once('listening', r));
const url = `http://127.0.0.1:${server.address().port}/`;

// Runs inside the page. Follows the same rules as src/sync/sync.cpp.
function pretendWatch(info) {
  const w = window.fake = { cmds: [], files: [], slow: 0, dropAt: 0, info };
  let listener, onDrop, authed = false, tx;
  const say = (op, code) => setTimeout(() => listener({ target: { value: new DataView(new Uint8Array([op, code, 0, 0, 0, 0]).buffer) } }));
  const gatt = { connected: false };
  w.drop = () => { gatt.connected = false; authed = false; onDrop(); };
  const chars = {
    2: { async writeValueWithResponse(b) {
      const op = b[0]; w.cmds.push([...b]);
      if (op === 1) { authed = new DataView(b.buffer).getUint32(1, true) === 123456; return say(op, authed ? 0 : 8); }
      if (!authed) return say(op, 1);
      if (op === 0x20) tx = { kind: b[1], got: [] };
      if (op === 0x21) { w.files.push(tx); if (tx.kind === 2) setTimeout(w.drop, 50); }
      if (op === 0x10) w.info.face = b[1];
      if (op === 0x14) {
        const mask = new DataView(b.buffer).getUint32(1, true);
        if (w.info.favorites === undefined || !mask || mask >>> w.info.faces.length) return say(op, 2);
        w.info.favorites = mask;
      }
      say(op, 0);
      if (op === 0x30) setTimeout(w.drop, 50);
    } },
    3: { async writeValueWithResponse(b) {
      if (w.slow) await new Promise(r => setTimeout(r, w.slow));
      tx.got.push(...b.slice(4));
      if (w.dropAt && tx.got.length >= w.dropAt) { w.dropAt = 0; w.drop(); throw new Error('GATT Server is disconnected.'); }
    } },
    4: { addEventListener: (_, f) => { listener = f; }, async startNotifications() {} },
    5: { async readValue() { return new DataView(new TextEncoder().encode(JSON.stringify(w.info)).buffer); } },
  };
  gatt.connect = async () => { gatt.connected = true; return { async getPrimaryService() { return { async getCharacteristic(u) { return chars[u[7]]; } }; } }; };
  Object.defineProperty(navigator, 'bluetooth', { configurable: true, value: { async requestDevice() {
    if (w.cancel) { w.cancel = false; throw new DOMException('User cancelled', 'NotFoundError'); }
    return { gatt, addEventListener: (_, f) => { onDrop = f; } };
  } } });
}
const NEW = { board: 'v20', version: '1.2.0-beta.1', protocol: 2, face: 1, battery: 72, launch: 0, faces: ['Minimal', 'Mission Clock', 'Earth Terminator', 'Phone Face', 'Starfield'] };
const STARS = { ...NEW, version: '1.3.0', protocol: 3, favorites: 31 };
const OLD = { face: 0, battery: 64, faces: ['Minimal', 'Mission Clock', 'Earth Terminator', 'Phone Face'] };  // firmware 1.0

const browser = await chromium.launch();
const errors = [];
async function open(info, { beforeOpen, ...options } = {}) {
  const context = await browser.newContext({ viewport: { width: 390, height: 844 }, deviceScaleFactor: 2, isMobile: true, hasTouch: true, timezoneId: 'America/New_York', ...options });
  const page = await context.newPage();
  page.setDefaultTimeout(8000);
  page.on('pageerror', e => errors.push(e.message));
  if (beforeOpen) await beforeOpen(page);
  if (info) await page.addInitScript(pretendWatch, info);
  await page.route('https://ll.thespacedevs.com/**', r => r.fulfill({ headers: { 'access-control-allow-origin': '*' }, json: { results: [{ name: 'Falcon 9 Block 5 | Starlink 10-42', net: new Date(Date.now() + 2e8).toISOString(), net_precision: { id: 1 },
    rocket: { configuration: { full_name: 'Falcon 9 Block 5' } }, launch_service_provider: { name: 'SpaceX' }, status: { name: 'Go for Launch' } }] } }));
  await page.goto(url);
  await page.waitForFunction(() => document.getElementById('faceName').textContent);
  return page;
}
const shot = (page, name) => page.screenshot({ path: new URL(`${name}.png`, out).pathname.replace(/^\/(\w:)/, '$1') });
const title = (page, text) => page.waitForFunction(t => !document.getElementById('notice').hidden && document.getElementById('noticeTitle').textContent.includes(t), text);
const fake = (page, f, arg) => page.evaluate(f, arg);
async function unlock(page) {
  await page.click('#main'); await page.fill('#code', '123456'); await page.click('#codeForm button'); await title(page, 'Ready');
}
const tile = name => `#grid [data-face="${name}"]`;
async function gallery(page) { await page.click('#pick'); await page.waitForSelector('#gallery:visible'); }
async function leave(page) { await page.click('#leave'); await page.waitForSelector('#editor:visible'); }
async function choose(page, name) { await gallery(page); await page.click(tile(name)); await page.click('#use'); await page.waitForSelector('#editor:visible'); }
const picture = readFileSync(new URL('icon-512.png', app));
const image = { name: 'photo.png', mimeType: 'image/png', buffer: picture };
async function fits(page, name) {
  assert.ok(await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth), `${name}: wider than the screen`);
  const small = await page.evaluate(() => [...document.querySelectorAll('button, .file, .switch, select, input:not([type=checkbox], [type=file], [type=range])')]
    .filter(e => e.offsetParent && e.getBoundingClientRect().height < 47.5).map(e => e.id || e.textContent));
  assert.deepEqual(small, [], `${name}: too small to tap`);
}

const tests = {
  async 'everything with new firmware'() {
    const page = await open(NEW);
    if (fontFile) { await page.goto(url + '#versions'); await page.setInputFiles('#font', fontFile); await page.waitForSelector('html.aeruno'); await page.click('#back'); }
    await shot(page, '1-not-connected'); await fits(page, 'start');
    await fake(page, () => { fake.cancel = true; }); await page.click('#main'); await title(page, 'No watch chosen');
    await page.click('#main'); await page.waitForSelector('#code:visible');
    await shot(page, '2-enter-code');
    await page.fill('#code', '111111'); await page.click('#codeForm button'); await title(page, 'Not unlocked');
    await page.fill('#code', '123456'); await page.click('#codeForm button'); await title(page, 'Ready');
    assert.equal(await page.textContent('#faceName'), 'Mission Clock');  // follows the watch
    assert.equal(await page.textContent('#battery'), '72%');
    assert.ok(await fake(page, () => fake.cmds.some(c => c[0] === 0x11)), 'clock not set');
    // Mission Clock
    await page.click('#find'); await title(page, 'Launch found');
    assert.equal(await page.inputValue('#launchName'), 'Starlink 10-42');
    await shot(page, '3-mission-clock'); await fits(page, 'mission');
    await page.click('#main'); await title(page, 'Face applied');
    assert.deepEqual(await fake(page, () => fake.cmds.slice(-3).map(c => c[0])), [0x12, 0x13, 0x10]);
    await page.fill('#launchName', 'By hand'); await page.click('#main'); await title(page, 'Face applied');
    assert.deepEqual(await fake(page, () => fake.cmds.slice(-2).map(c => c[0])), [0x12, 0x10], 'old details sent with a typed launch');
    await page.fill('#launchTime', ''); await page.click('#main'); await title(page, 'Not sent');
    await page.fill('#launchName', '');
    // Choosing previews only; sending applies
    const before = await fake(page, () => fake.cmds.length);
    await gallery(page); await fits(page, 'gallery');
    assert.equal(await page.evaluate(() => getComputedStyle(document.getElementById('grid')).gridTemplateColumns.split(' ').length), 3);
    assert.equal(await page.locator('#filters').isVisible(), false);  // nothing starred or animated here
    await page.click(tile('Starfield')); await page.waitForTimeout(100); await shot(page, '4-choose-a-face');
    assert.equal(await page.textContent('#chosenName'), 'Starfield');
    await page.goBack(); await page.waitForSelector('#editor:visible');
    assert.equal(await page.textContent('#faceName'), 'Mission Clock', 'looking at a face chose it');
    await choose(page, 'Starfield'); assert.equal(await page.textContent('#faceName'), 'Starfield');
    assert.equal(await fake(page, () => fake.cmds.length), before, 'sent before Send was tapped');
    await shot(page, '5-starfield');
    await page.click('#main'); await title(page, 'Face applied'); await shot(page, '6-face-applied');
    assert.equal(await fake(page, () => fake.info.face), 4);
    // Phone Face
    await choose(page, 'Phone Face'); await page.setInputFiles('#image', image);
    await page.waitForFunction(() => document.getElementById('imageLabel').textContent.includes('another'));
    await page.click('#view', { position: { x: 100, y: 30 } }); await page.selectOption('#style', '1'); await page.click('#fit');
    await shot(page, '7-your-own-image'); await fits(page, 'photo');
    await fake(page, () => { fake.slow = 150; }); await page.click('#main'); await title(page, 'Sending');
    await page.waitForFunction(() => parseInt(document.getElementById('percent').textContent) >= 40); await shot(page, '8-sending');
    await title(page, 'Face applied');
    const photo = await fake(page, () => fake.files.at(-1).got);
    assert.equal(photo.length, 5008); assert.deepEqual(photo.slice(3, 7), [1, 100, 30, 0]);
    assert.ok(await page.locator('#work').isVisible());
    await page.selectOption('#color', '1'); assert.equal(await page.textContent('#main'), 'Send to Watchy');
    await page.selectOption('#color', '0');
    // A drop in the middle keeps the draft, also after a reload
    await fake(page, () => { fake.dropAt = 2000; }); await page.click('#main'); await title(page, 'Connection lost');
    assert.equal(await page.textContent('#main'), 'Reconnect'); await shot(page, '9-connection-lost');
    await page.click('#main'); await page.fill('#code', '123456'); await page.click('#codeForm button'); await title(page, 'Ready');
    assert.equal(await page.textContent('#faceName'), 'Phone Face'); await page.click('#main'); await title(page, 'Face applied');
    assert.deepEqual(await fake(page, () => fake.files.at(-1).got), photo);
    assert.equal(await page.textContent('#main'), 'Finish and show the face'); await page.click('#main'); await title(page, 'Done'); await page.waitForTimeout(150); await title(page, 'Done');
    assert.equal(await page.textContent('#main'), 'Connect to Watchy');
    await page.reload(); await page.waitForFunction(() => document.getElementById('imageLabel').textContent.includes('another'));
    assert.equal(await page.inputValue('#style'), '1');
    if (fontFile) await page.waitForSelector('html.aeruno');
    await page.context().close();
  },
  async 'favorites'() {
    const page = await open(STARS), on = () => page.$$eval('#grid button', l => l.map(b => (b.querySelector('.title svg') ? 1 : 0)).join(''));
    const star = async name => { await page.click(tile(name)); await page.click('#star'); };
    const favorites = () => fake(page, () => fake.info.favorites), commands = () => fake(page, () => fake.cmds.map(c => c[0]));
    if (fontFile) { await page.goto(url + '#versions'); await page.setInputFiles('#font', fontFile); await page.waitForSelector('html.aeruno'); await page.click('#back'); }
    await gallery(page); assert.equal(await page.locator('#star').isVisible(), false); await leave(page);  // not known before the first connection
    await unlock(page); await gallery(page);
    assert.equal(await on(), '11111'); await fits(page, 'stars');
    const before = (await commands()).length;
    await star('Earth Terminator'); await star('Phone Face');
    assert.equal(await on(), '11001'); assert.equal((await commands()).length, before, 'sent before Send was tapped');
    await page.click('#filters button:has-text("Starred")'); assert.equal(await on(), '111'); await page.click('#filters button:has-text("All")');
    await page.waitForTimeout(100); await shot(page, '13-favorites');
    await leave(page); assert.equal(await page.textContent('#faceName'), 'Mission Clock');  // starring does not choose
    await page.click('#main'); await title(page, 'Face applied');
    assert.equal(await favorites(), 0b10011); assert.equal(await fake(page, () => fake.info.face), 1);
    // Nothing changed, so the stars are not sent again. A face without a star can be sent
    await choose(page, 'Earth Terminator'); await page.click('#main'); await title(page, 'Face applied');
    assert.equal((await commands()).filter(c => c === 0x14).length, 1); assert.equal(await fake(page, () => fake.info.face), 2);
    // The last star stays
    await gallery(page); await star('Minimal'); await star('Mission Clock'); await star('Starfield'); await title(page, 'Keep one star');
    assert.equal(await on(), '00001');
    // Edits survive a drop, and a reload in the gallery without the watch
    await fake(page, () => fake.drop()); await title(page, 'Connection lost'); await star('Phone Face'); assert.equal(await on(), '00011');
    await page.waitForTimeout(100); await page.reload(); await page.waitForSelector('#grid button'); assert.equal(await on(), '00011');
    await leave(page); await unlock(page); await gallery(page); assert.equal(await on(), '00011'); await leave(page);
    await page.click('#main'); await title(page, 'Face applied'); assert.equal(await favorites(), 0b11000);
    assert.equal(await page.textContent('#main'), 'Finish and show the face');
    // Back on 1.2: no stars, and an unsent change must not block Finish
    await gallery(page); await star('Minimal'); await leave(page);
    await fake(page, () => { delete fake.info.favorites; fake.info.version = '1.2.0'; fake.drop(); }); await title(page, 'Connection lost');
    await unlock(page); await gallery(page); assert.equal(await page.locator('#star').isVisible(), false); assert.match(await page.textContent('#starHint'), /1\.3/); await leave(page);
    await page.click('#main'); await title(page, 'Face applied');
    assert.equal(await page.textContent('#main'), 'Finish and show the face');
    await page.context().close();
  },
  async 'animated previews'() {
    // Pretends that Minimal is animated: each frame adds 1,000 steps.
    const js = readFileSync(new URL('faces.js', app), 'utf8').replace('wasm.face_frames(i)', 'i ? 1 : 4').replace('battery, steps,', 'battery, steps + frame * 1000,');
    for (const reducedMotion of ['no-preference', 'reduce']) {
      const page = await open(null, { reducedMotion, beforeOpen: p => p.route('**/faces.js', r => r.fulfill({ contentType: 'text/javascript', body: js })) });
      const seen = (selector, wait = 1300) => page.evaluate(async ([s, ms]) => {
        const all = new Set(), end = Date.now() + ms;
        while (Date.now() < end) { all.add(document.querySelector(s).toDataURL()); await new Promise(r => setTimeout(r, 50)); }
        return all.size;
      }, [selector, wait]);
      await gallery(page); await page.click(tile('Minimal'));
      const moving = reducedMotion === 'no-preference';
      assert.equal(await seen(tile('Minimal') + ' canvas') > 1, moving, 'tile'); assert.equal(await seen('#large') > 1, moving, 'larger preview');
      assert.equal(await seen(tile('Phone Face') + ' canvas'), 1, 'a still face moved');
      await page.click('#filters button:has-text("Animated")'); assert.equal(await page.locator('#grid button').count(), 1);
      await page.click('#use'); await page.waitForSelector('#editor:visible'); assert.equal(await seen('#view') > 1, moving, 'main preview');
      await page.context().close();
    }
  },
  async 'versions and old firmware'() {
    const page = await open(OLD);
    if (fontFile) { await page.goto(url + '#versions'); await page.setInputFiles('#font', fontFile); await page.waitForSelector('html.aeruno'); await page.click('#back'); }
    else await shot(page, '12-without-the-font');
    await choose(page, 'Starfield');  // not on this watch, so connecting falls back to a face it has
    await unlock(page); assert.equal(await page.textContent('#faceName'), 'Minimal');
    await gallery(page); assert.equal(await page.locator('#grid button').count(), 4); await leave(page);
    await choose(page, 'Mission Clock'); await page.click('#find'); await title(page, 'Launch found');
    await page.click('#main'); await title(page, 'Face applied');
    assert.ok(!await fake(page, () => fake.cmds.some(c => c[0] === 0x13)), 'firmware 1.0 has no details command');
    await page.click('#device'); await page.waitForSelector('#versions button');
    assert.match(await page.textContent('#installed'), /1\.0\.0/);
    await page.evaluate(() => scrollTo(0, 0)); await page.waitForTimeout(100); await shot(page, '10-versions'); await fits(page, 'versions');
    await page.setInputFiles('#font', { name: 'bad.otf', mimeType: 'font/otf', buffer: Buffer.from('nope') }); await title(page, 'not a font');
    await page.click('summary'); await page.setInputFiles('#fw', { name: 'wrong.bin', mimeType: 'application/octet-stream', buffer: Buffer.alloc(5000) });
    await page.click('#sendFw'); await title(page, 'Not installed');
    await page.click('[aria-label="Install 1.1.0"]'); await title(page, 'Installed'); await page.waitForTimeout(150); await title(page, 'Installed');
    assert.equal(await fake(page, () => fake.files.at(-1).got.length), 6000);
    await page.goBack(); await page.waitForSelector('#editor:visible');
    await page.context().close();
  },
  async 'no Bluetooth, no previews, narrow screen and large text'() {
    const page = await open(null, { viewport: { width: 320, height: 640 } });
    await page.evaluate(() => Object.defineProperty(navigator, 'bluetooth', { configurable: true, value: undefined }));
    await page.click('#main'); await title(page, 'No Bluetooth');
    await page.addStyleTag({ content: 'html { font-size: 32px; }' });  // text at 200%
    if (fontFile) { await page.goto(url + '#versions'); await page.setInputFiles('#font', fontFile); await page.waitForSelector('html.aeruno'); await page.click('#back'); }
    for (const name of ['Mission Clock', 'Phone Face', 'Earth Terminator']) { await gallery(page); await fits(page, 'gallery at 200%'); await leave(page); await choose(page, name); await fits(page, name + ' at 200%'); }
    await gallery(page); await page.click(tile("Earth Terminator")); await shot(page, "14-gallery-large-text"); await leave(page);
    await shot(page, '11-narrow-large-text');
    await page.goto(url + '#versions'); await fits(page, 'versions at 200%');
    await page.route('**/faces.wasm', r => r.abort()); await page.goto(url); await page.reload();
    await page.waitForFunction(() => document.getElementById('faceName').textContent);
    await gallery(page); assert.ok(await page.locator('#grid button').count() > 1); await leave(page);  // still usable without previews
    await page.context().close();
  },
};
const results = await Promise.allSettled(Object.entries(tests).map(async ([name, t]) => { try { await t(); console.log('ok  ', name); } catch (e) { console.log('FAIL', name, '\n', e.stack); throw e; } }));
await browser.close(); server.close();
assert.deepEqual(errors, []);
if (results.some(r => r.status === 'rejected')) process.exit(1);
