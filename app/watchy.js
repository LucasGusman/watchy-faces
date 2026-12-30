// Talks to the watch and packs images. No page code in here, so it can be tested in Node.
export const PHOTO_SIZE = 5008;
const id = n => `7a1e000${n}-5c4b-4d1f-9b6e-2f0c6d3a9e10`;
export const SERVICE = id(1);
const OP = { AUTH: 0x01, FACE: 0x10, TIME: 0x11, LAUNCH: 0x12, DETAILS: 0x13, FAVORITES: 0x14, BEGIN: 0x20, END: 0x21, ABORT: 0x22, CLOSE: 0x30, DATA: 0x40 };
export const KIND = { PHOTO: 1, FIRMWARE: 2 };
const ERRORS = {
  1: 'Enter the code first.', 2: 'The watch did not accept that data.', 3: 'The transfer got out of step. Try again.',
  4: 'The watch could not save it.', 5: 'The file was damaged on the way. Try again.',
  6: 'That is not a firmware file this watch can run.', 7: 'Watch battery is too low. Charge it first.', 8: 'Wrong code.',
};

export function u32(n) { return [n & 255, (n >>> 8) & 255, (n >>> 16) & 255, (n >>> 24) & 255]; }

// gray: 40,000 brightness values (0-255). Returns 40,000 values of 0 or 1 (1 = white).
export function toBlackWhite(gray, { dither = true, threshold = 128 } = {}) {
  const px = Float32Array.from(gray), out = new Uint8Array(40000);
  for (let y = 0; y < 200; y++) for (let x = 0; x < 200; x++) {
    const i = y * 200 + x, white = px[i] >= threshold;
    out[i] = white ? 1 : 0;
    if (!dither) continue;
    // Floyd-Steinberg: pass the rounding error on to the neighbors
    const e = (px[i] - (white ? 255 : 0)) / 16;
    if (x < 199) px[i + 1] += e * 7;
    if (y < 199) {
      if (x > 0) px[i + 199] += e * 3;
      px[i + 200] += e * 5;
      if (x < 199) px[i + 201] += e;
    }
  }
  return out;
}

export function packPhoto(bits, { style = 2, x = 100, y = 160, white = false } = {}) {
  const out = new Uint8Array(PHOTO_SIZE);
  out.set([0x57, 0x46, 1, style, x, y, white ? 1 : 0, 0]);
  bits.forEach((b, i) => { if (b) out[8 + (i >> 3)] |= 0x80 >> (i & 7); });
  return out;
}

export function checkFirmware(bytes, info = {}) {
  if (bytes.length < 1024 || bytes[0] !== 0xE9) throw new Error('Choose the file named firmware.bin.');
  if (bytes[12] !== 0 || bytes[13] !== 0) throw new Error('That firmware is for a different chip.');
  if (bytes.length > 0x1E0000) throw new Error('That firmware is too big for wireless updates (limit 1.9 MB).');
  const board = firmwareBoard(bytes);
  if (board && info.board && board !== info.board) throw new Error(`That firmware is for a ${board} board. This watch is ${info.board}.`);
}

// Firmware since 1.1 carries this text, so a file for the wrong board can be refused.
export function firmwareBoard(bytes) {
  const text = new TextDecoder('latin1').decode(bytes);
  return /"board":"(v\d+)","version":/.exec(text)?.[1] ?? null;
}

export async function loadVersions(fetcher = fetch) {
  const r = await fetcher('versions.json', { cache: 'no-store' });
  if (!r.ok) throw new Error('The version list could not be loaded.');
  return r.json();
}

// Downloads one version and makes sure it is complete and fits this watch.
export async function getFirmware(v, info = {}, fetcher = fetch) {
  if (info.board && info.board !== v.board) throw new Error(`That version is for a ${v.board} board. This watch is ${info.board}.`);
  const r = await fetcher(v.file, { cache: 'no-store' });
  if (!r.ok) throw new Error('The download failed. Try again.');
  const bytes = new Uint8Array(await r.arrayBuffer());
  const sum = [...new Uint8Array(await crypto.subtle.digest('SHA-256', bytes))].map(b => b.toString(16).padStart(2, '0')).join('');
  if (bytes.length !== v.size || sum !== v.sha256) throw new Error('The download was damaged. Try again.');
  checkFirmware(bytes, info);
  return bytes;
}

// The watch's fonts only have plain ASCII letters.
export function ascii(text, max) {
  return (text ?? '').normalize('NFKD').replace(/[\u0300-\u036f]/g, '').replace(/[^ -~]/g, ' ').trim().slice(0, max);
}

// "Space Launch Complex 41" at Cape Canaveral SFS becomes "SLC-41, Canaveral", so it fits.
function pad(p) {
  const name = (p?.name ?? '').replace(/^Space Launch Complex /, 'SLC-').replace(/^Launch Complex /, 'LC-');
  const place = (p?.location?.name ?? '').split(',')[0].replace(/^Cape | (SFS|SFB|Space).*$/g, '');
  return [name, place].filter(Boolean).join(', ');
}

// Five lines of at most 31 characters: rocket, company, pad, mission, status.
export function launchDetails(l) {
  const m = l.mission;
  return [l.rocket?.configuration?.full_name, l.launch_service_provider?.name, pad(l.pad),
    [m?.orbit?.abbrev, m?.type].filter(Boolean).join(' '), l.status?.name].map(t => ascii(t, 31)).join('\n');
}

// Starred faces: the watch keeps one bit per face, the page keeps names.
export const starNames = (mask, faces) => faces.filter((_, i) => (mask >>> i) & 1);
export const starMask = (names, faces) => faces.reduce((m, name, i) => (names.includes(name) ? m | (1 << i) : m), 0) >>> 0;

export class Watch {
  constructor(onDisconnect = () => {}) { this.onDisconnect = onDisconnect; this.waiting = null; this.busy = Promise.resolve(); }

  async connect(bluetooth) {
    this.device = await bluetooth.requestDevice({ filters: [{ services: [SERVICE] }] });
    this.device.addEventListener('gattserverdisconnected', () => {
      this.waiting?.reject(new Error('The watch disconnected.'));
      this.onDisconnect();
    });
    const server = await this.device.gatt.connect();
    const s = await server.getPrimaryService(SERVICE);
    [this.control, this.data, this.status, this.infoChar] = await Promise.all([2, 3, 4, 5].map(n => s.getCharacteristic(id(n))));
    this.status.addEventListener('characteristicvaluechanged', e => this.onStatus(e.target.value));
    await this.status.startNotifications();
  }

  onStatus(v) {
    const op = v.getUint8(0), code = v.getUint8(1);
    if (op === OP.DATA) this.dataError = new Error(ERRORS[code] ?? `Error ${code}`);
    if (this.waiting?.op !== op) return;
    const w = this.waiting;
    code === 0 ? w.resolve() : w.reject(new Error(ERRORS[code] ?? `Error ${code}`));
  }

  // One command at a time: send it, then wait for the watch to answer.
  command(op, bytes = []) {
    const run = this.busy.then(async () => {
      let timer;
      const answer = new Promise((resolve, reject) => {
        this.waiting = { op, resolve, reject };
        timer = setTimeout(() => reject(new Error('The watch did not answer.')), 15000);
      });
      answer.catch(() => {});
      try {
        await this.control.writeValueWithResponse(new Uint8Array([op, ...bytes]));
        await answer;
      } finally { clearTimeout(timer); this.waiting = null; }
    });
    this.busy = run.catch(() => {});
    return run;
  }

  auth(code) { return this.command(OP.AUTH, u32(Number(code))); }
  async info() { return JSON.parse(new TextDecoder().decode(await this.infoChar.readValue())); }
  setFace(i) { return this.command(OP.FACE, [i]); }
  setTime(now = new Date()) {
    const tz = -now.getTimezoneOffset();
    return this.command(OP.TIME, [...u32(Math.round(now.getTime() / 1000)), tz & 255, (tz >> 8) & 255]);
  }
  setLaunch(date, name) {
    const text = [...name].slice(0, 47).map(c => (c >= ' ' && c <= '~' ? c.charCodeAt(0) : 32));
    return this.command(OP.LAUNCH, [...u32(date ? Math.round(date.getTime() / 1000) : 0), ...text]);
  }
  // Needs protocol 2 (firmware 1.1). Send it after setLaunch, which clears old details.
  setDetails(text) { return this.command(OP.DETAILS, [...new TextEncoder().encode(text)]); }
  // Needs firmware that reports favorites (1.3). Bit 0 is face 0.
  setFavorites(mask) { return this.command(OP.FAVORITES, u32(mask)); }
  close() { return this.command(OP.CLOSE); }

  async send(kind, bytes, onProgress = () => {}) {
    const sha = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes));
    this.dataError = null;
    await this.command(OP.BEGIN, [kind, ...u32(bytes.length), ...sha]);
    try {
      for (let at = 0; at < bytes.length; at += 500) {
        const part = bytes.subarray(at, at + 500), packet = new Uint8Array(4 + part.length);
        packet.set(u32(at)); packet.set(part, 4);
        await this.data.writeValueWithResponse(packet);
        if (this.dataError) throw this.dataError;
        onProgress((at + part.length) / bytes.length);
      }
    } catch (e) {
      if (this.device.gatt.connected) await this.command(OP.ABORT).catch(() => {});
      throw e;
    }
    await this.command(OP.END);
  }
}

// Next Florida launch with a time known to the hour or better. Launch Library 2, free tier.
export async function nextLaunch(fetcher = fetch) {
  const r = await fetcher('https://ll.thespacedevs.com/2.3.0/launches/upcoming/?location__ids=12,27&limit=10&mode=normal');
  if (r.status === 429) throw new Error('Too many launch lookups. Try again in an hour.');
  if (!r.ok) throw new Error('Launch lookup failed.');
  const now = Date.now();
  const l = (await r.json()).results.find(l => l.net_precision?.id <= 2 && Date.parse(l.net) > now);
  if (!l) throw new Error('No Florida launch has a firm time yet.');
  // "Falcon 9 Block 5 | Starlink 10-42" becomes "Starlink 10-42", which fits the watch
  return { name: l.name.split('|').pop().trim() || l.name, date: new Date(l.net), details: launchDetails(l) };
}
