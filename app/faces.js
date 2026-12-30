// Draws the watch's own faces in the page. faces.wasm is built by tools/web/build.py.
// The preview is optional: without it, everything else on the page still works.
let wasm = null;
export const faceNames = [], faceFrames = [];  // frames: 1 = still, more = animated

export async function loadFaces(source) {
  const bytes = source ?? await (await fetch('faces.wasm')).arrayBuffer();
  const { instance } = await WebAssembly.instantiate(bytes, {});
  instance.exports._initialize();
  wasm = instance.exports;
  faceNames.length = faceFrames.length = 0;
  for (let i = 0; i < wasm.face_count(); i++) {
    const at = wasm.face_name(i), memory = new Uint8Array(wasm.memory.buffer);
    faceNames.push(new TextDecoder().decode(memory.subarray(at, memory.indexOf(0, at))));
    faceFrames.push(wasm.face_frames(i));
  }
}

// Returns 5,000 bytes (1 bit per pixel, 1 = white), or null if this face is unknown here.
export function drawFace(name, { now = new Date(), tzMinutes = -now.getTimezoneOffset(), battery = 80, steps = 0,
  launchUtc = 0, launchName = '', photo = null, dark = false, wifi = false, frame = 0 } = {}) {
  const face = faceNames.indexOf(name);
  if (!wasm || face < 0) return null;
  const memory = () => new Uint8Array(wasm.memory.buffer);
  const text = [...launchName].slice(0, 47).map(c => (c >= ' ' && c <= '~' ? c.charCodeAt(0) : 32));
  memory().set([...text, 0], wasm.launch_name_buffer());
  if (photo) memory().set(photo, wasm.photo_buffer());
  const local = new Date(now.getTime() + tzMinutes * 60000);
  const at = wasm.draw_face(face, Math.floor(now / 1000), tzMinutes, local.getUTCFullYear(), local.getUTCMonth() + 1,
    local.getUTCDate(), local.getUTCDay(), local.getUTCHours(), local.getUTCMinutes(), battery, steps, launchUtc, photo ? 1 : 0, dark ? 1 : 0, wifi ? 1 : 0, frame % faceFrames[face]);
  return memory().slice(at, at + 5000);
}

export function paint(canvas, bits) {
  const ctx = canvas.getContext('2d'), img = ctx.createImageData(200, 200), pixels = new Uint32Array(img.data.buffer);
  for (let i = 0; i < 40000; i++) pixels[i] = bits[i >> 3] & (0x80 >> (i & 7)) ? 0xFFE3EAE9 : 0xFF131110;  // alpha, blue, green, red
  ctx.putImageData(img, 0, 0);
}
