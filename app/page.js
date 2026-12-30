// The screens. Bluetooth is in watchy.js, face previews in faces.js, storage in saved.js.
import { Watch, KIND, toBlackWhite, packPhoto, checkFirmware, nextLaunch, loadVersions, getFirmware, starNames, starMask } from './watchy.js';
import { loadFaces, faceNames, faceFrames, drawFace, paint } from './faces.js';
import { load, save, forget } from './saved.js';

const $ = id => document.getElementById(id);
const PHOTO = 'Phone Face', MISSION = 'Mission Clock';
let watch = null, info = null, ready = false, working = false, unlocking = false, leaving = false, lostWatch = false, sent = false, hideLater;
let faces = [], face = '', chosen = false;   // chosen: picked by hand, so connecting must not change it
let watchStars = null, stars = null;   // starred face names. watchStars: on the watch, null if it can't. stars: changed here, not sent yet
let picture = null, bits = null, timeX = 100, timeY = 165, details = '', versions = [];

// ---- messages above the main button ----
function notice(title, text = '', { bad = false, progress = null, brief = false } = {}) {
  clearTimeout(hideLater);
  if (brief) hideLater = setTimeout(() => notice(''), 4000);
  $('notice').hidden = !title;
  $('notice').className = bad ? 'panel bad' : 'panel';
  if ($('noticeTitle').textContent !== title) $('noticeTitle').textContent = title;  // so it is read out once
  if ($('noticeText').textContent !== text) $('noticeText').textContent = text;
  $('noticeText').hidden = !text;
  $('steps').hidden = progress === null;
  const known = typeof progress === 'number';
  $('steps').className = known ? 'steps' : 'steps wait';
  [...$('steps').children].forEach((s, i) => s.classList.toggle('full', known && progress * 5 >= i + 1));
  $('percent').textContent = known ? `${Math.round(progress * 100)}%` : '';
}
const showProgress = (title, text) => p => p < 1 ? notice(title, text, { progress: p }) : notice('Waiting for Watchy', 'Checking that everything arrived.', { progress: 'wait' });

function refresh() {
  const onVersions = !$('versionsScreen').hidden, choosing = galleryOpen();
  $('chosen').hidden = !choosing; $('dock').classList.toggle('choosing', choosing);
  $('codeForm').hidden = !unlocking || working || choosing;
  $('main').hidden = choosing || working || unlocking || (ready && onVersions && !sent);
  $('main').textContent = ready ? (sent ? 'Finish and show the face' : 'Send to Watchy') : lostWatch ? 'Reconnect' : 'Connect to Watchy';
  $('done').hidden = !ready || working || sent || choosing;
  $('link').className = ready || unlocking ? 'on' : '';
  $('linkText').textContent = ready || unlocking ? 'Bluetooth connected' : 'Not connected';
  $('battery').textContent = info && ready ? `${info.battery}%` : '';
  document.querySelectorAll('#versions button').forEach(b => { b.disabled = !ready || working; });
  $('sendFw').disabled = !ready || working || !$('fw').files.length;
  $('find').disabled = working;
}

// Runs one job at a time and shows how it ended.
async function act(title, job, { text = '', failed = 'That did not work' } = {}) {
  if (working) return;
  const lostBefore = lostWatch;
  working = true; notice(title, text, { progress: 'wait' }); refresh();
  try { await job(); } catch (e) {
    if (lostWatch && !lostBefore) notice('Connection lost', 'Your edits are still on this phone. Press Back on the watch, then reconnect.', { bad: true });
    else notice(e.name === 'NotFoundError' ? 'No watch chosen' : failed, e.name === 'NotFoundError' ? 'Press Back on the watch to open phone sync, then connect.' : e.message, { bad: true });
  }
  working = false; refresh();
}

// ---- connecting ----
function disconnected(from) {
  if (from !== watch) return;
  const expected = leaving;
  ready = unlocking = leaving = false; watch = null;
  if (!expected) {
    lostWatch = true;
    if (!working) notice('Connection lost', 'Your edits are still on this phone. Press Back on the watch, then reconnect.', { bad: true });
  }
  refresh();
}
function connect() {
  if (!navigator.bluetooth) return notice('No Bluetooth here', 'Open this page in Chrome on Android.', { bad: true });
  lostWatch = leaving = false;
  act('Connecting', async () => {
    const w = new Watch(() => disconnected(w));
    watch = w;
    await w.connect(navigator.bluetooth);
    unlocking = true; $('code').value = ''; notice('');
  }, { text: 'Choose Watchy in the list.', failed: 'Could not connect' }).then(() => { if (unlocking) $('code').focus(); });
}
$('codeForm').onsubmit = e => {
  e.preventDefault();
  act('Checking the code', async () => {
    await watch.auth($('code').value);
    await watch.setTime();
    info = await watch.info();
    ready = true; unlocking = false;
    faces = info.faces; save('faces', faces).catch(() => {});
    keepStars(info.favorites === undefined ? null : starNames(info.favorites, faces));
    if (stars) { stars = stars.filter(n => faces.includes(n)); if (!stars.length) stars = null; }
    if (!chosen || !faces.includes(face)) face = faces[info.face] ?? faces[0];
    showFace(); showVersions();
    sent = false;
    notice('Ready', 'The watch clock is set.', { brief: true });
  }, { failed: 'Not unlocked' });
};

// ---- choosing and sending a face ----
const local = d => new Date(d - d.getTimezoneOffset() * 60000).toISOString().slice(0, 16);
const launchDraft = () => { const t = new Date($('launchTime').value); return isNaN(t) ? null : t; };
const photoDraft = () => bits && packPhoto(bits, { style: Number($('style').value), x: timeX, y: timeY, white: $('color').value === '1' });

function preview(name, frame = 0) {
  const t = launchDraft();
  return drawFace(name, {
    frame,
    battery: info?.battery ?? 80, photo: photoDraft(),
    launchUtc: t ? Math.round(t / 1000) : info?.launch ?? 0,
    launchName: t ? $('launchName').value.trim() || 'Launch' : 'Launch',
  }) ?? (name === PHOTO ? photoDraft()?.slice(8) ?? null : null);
}
function showPreview() {
  const image = preview(face, frame);
  if (image) paint($('view'), image);
  else {
    const c = $('view').getContext('2d');
    c.fillStyle = '#E9EAE3'; c.fillRect(0, 0, 200, 200);
    c.fillStyle = '#101113'; c.font = '16px sans-serif'; c.textAlign = 'center'; c.fillText('No preview', 100, 105);
  }
}
const STAR = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2.8l2.9 5.900 6.500.900-4.700 4.600 1.100 6.500-5.800-3.100-5.800 3.100 1.100-6.500-4.700-4.600 6.500-.900z"/></svg>';
function keepStars(names) { watchStars = names; save('stars', names).catch(() => {}); }
const starred = name => !!watchStars && (stars ?? watchStars).includes(name);
const moves = name => faceFrames[faceNames.indexOf(name)] > 1;

// The gallery. Tapping a face only looks at it; "Use this face" chooses it.
const FILTERS = { All: () => true, Starred: starred, Animated: moves };
let look = '', filter = 'All', frame = 0, tiles = [], opened = false;   // opened: from this page, so going back returns to the face
const galleryOpen = () => !$('gallery').hidden;
function drawTile(canvas, name) { const image = preview(name, frame); if (image) paint(canvas, image); return !!image; }
function showGallery() {
  if (!faces.includes(look)) look = face;
  const useful = Object.keys(FILTERS).filter(k => k === 'All' || faces.some(FILTERS[k]));
  if (!useful.includes(filter)) filter = 'All';
  $('filters').hidden = useful.length < 2;
  $('filters').replaceChildren(...useful.map(k => {
    const b = document.createElement('button'), n = document.createElement('span');
    n.className = 'mono'; n.textContent = faces.filter(FILTERS[k]).length;
    b.append(k, n); b.setAttribute('aria-pressed', k === filter);
    b.onclick = () => { filter = k; showGallery(); scrollTo(0, 0); [...$('filters').children].find(c => c.textContent.startsWith(k)).focus({ preventScroll: true }); };
    return b;
  }));
  $('starHint').hidden = !ready || !!watchStars;
  $('starHint').textContent = 'To choose which faces Up and Down flip through, install version 1.3 or newer on the watch.';
  tiles = [];
  $('grid').replaceChildren(...faces.filter(FILTERS[filter]).map(name => {
    const b = document.createElement('button'), title = document.createElement('span');
    let pic = document.createElement('canvas');
    pic.width = pic.height = 200;
    if (drawTile(pic, name)) tiles.push({ name, pic });
    else { pic = document.createElement('span'); pic.className = 'none'; pic.textContent = '?'; }
    pic.setAttribute('aria-hidden', 'true');
    title.className = 'title'; title.textContent = name;
    if (starred(name)) title.insertAdjacentHTML('beforeend', STAR);
    b.append(pic, title);
    if (ready && name === info.faces[info.face]) { const sub = document.createElement('span'); sub.className = 'sub'; sub.textContent = 'On the watch'; b.append(sub); }
    b.dataset.face = name; b.setAttribute('aria-pressed', name === look);
    b.onclick = () => { look = name; showGallery(); const again = tile(name); again.focus({ preventScroll: true }); bringUp(again); };
    return b;
  }));
  $('chosenName').textContent = look; $('large').setAttribute('aria-label', `Preview of ${look}`);
  $('large').hidden = !drawTile($('large'), look);
  $('star').hidden = !watchStars;
  $('star').innerHTML = STAR; $('star').setAttribute('aria-label', `${look} in the Up and Down rotation`); $('star').setAttribute('aria-pressed', starred(look));
  $('chosenText').textContent = !watchStars ? '' : starred(look) ? 'Starred for Up, Down' : 'Not starred';
}
function bringUp(b) {  // scrolls just enough to show this face above the panel
  $('grid').style.setProperty('--dock', `${$('dock').offsetHeight + 16}px`);
  b.scrollIntoView({ block: 'nearest' });
}
const tile = name => [...$('grid').children].find(b => b.dataset.face === name);
$('star').onclick = () => {
  const now = stars ?? watchStars, on = !now.includes(look);
  if (!on && now.length === 1) return notice('Keep one star', 'Up and Down need at least one face.', { bad: true });
  stars = on ? [...now, look] : now.filter(n => n !== look);
  showGallery(); edited();
};
const leaveGallery = () => { if (opened) history.back(); else location.hash = ''; };
$('pick').onclick = () => { opened = true; location.hash = '#faces'; };
$('leave').onclick = leaveGallery;
$('use').onclick = () => { face = look; chosen = true; showFace(); edited(); leaveGallery(); };

// Animated faces move twice a second, about as fast as the watch's screen could. Only what is on screen is drawn.
const calm = matchMedia('(prefers-reduced-motion: reduce)');
setInterval(() => {
  if (document.hidden || calm.matches || !faceFrames.some(n => n > 1)) return;
  frame++;
  if (!galleryOpen()) { if (moves(face)) showPreview(); return; }
  for (const { name, pic } of tiles) {
    const r = pic.getBoundingClientRect();
    if (moves(name) && r.bottom > 0 && r.top < innerHeight) drawTile(pic, name);
  }
  if (moves(look)) drawTile($('large'), look);
}, 500);

function showOptions() {
  $('photoOptions').hidden = face !== PHOTO;
  $('launchOptions').hidden = face !== MISSION;
  $('plainOptions').hidden = face === PHOTO || face === MISSION;
  $('work').classList.toggle('stay', face === PHOTO && !!bits);
  $('view').classList.toggle('move', face === PHOTO && !!bits);
}
function showFace() {
  $('faceName').textContent = face;
  $('view').setAttribute('aria-label', `Preview of ${face}`);
  showPreview(); showOptions();
  if (galleryOpen()) showGallery();
  refresh();
}

// Something changed since the last send, so offer Send again.
function edited() {
  sent = false; saveDraft();
  if (!working && !lostWatch) notice('');
  refresh();
}

function send() {
  const name = face;
  const photo = name === PHOTO ? photoDraft() : null, t = name === MISSION ? launchDraft() : null;
  const title = $('launchName').value.trim(), extra = details, newStars = stars;
  act(`Sending ${name}`, async () => {
    if (name === MISSION && title && !t) throw new Error('Choose a liftoff time first.');
    if (photo) await watch.send(KIND.PHOTO, photo, showProgress(`Sending ${name}`, 'Your image is on its way.'));
    if (t) {
      await watch.setLaunch(t, title || 'Launch');
      if (extra && info.protocol >= 2) await watch.setDetails(extra);
      info.launch = Math.round(t / 1000);
    }
    if (newStars && watchStars) {
      await watch.setFavorites(starMask(newStars, info.faces));
      keepStars(newStars);
      if (stars === newStars) stars = null;  // unless changed again meanwhile
    }
    const i = info.faces.indexOf(name);
    if (i < 0) throw new Error('This version of the watch does not have that face.');
    await watch.setFace(i); info.face = i;
    chosen = face !== name; saveDraft();  // next time, start from whatever the watch shows
    if (galleryOpen()) showGallery();
    sent = face === name && !(stars && watchStars);
    notice('✓ Face applied', `${name} is on your Watchy. Finish to show it.`);
  }, { failed: 'Not sent' });
}
$('main').onclick = () => !ready ? connect() : sent ? finish() : send();
$('done').onclick = finish;
function finish() { act('Closing', async () => {
  leaving = true;
  try { await watch.close(); } catch (e) { if (ready) { leaving = false; throw e; } }  // the watch may hang up before it answers
  ready = false;
  notice('✓ Done', 'Press Back on the watch to sync again.');
}); }

// ---- Phone Face ----
function redraw() {
  bits = null;
  if (picture) {
    const c = new OffscreenCanvas(200, 200).getContext('2d', { willReadFrequently: true });
    c.fillStyle = '#fff'; c.fillRect(0, 0, 200, 200);
    const { width: w, height: h } = picture, k = $('fit').checked ? Math.min(200 / w, 200 / h) : Math.max(200 / w, 200 / h);
    c.drawImage(picture, (200 - w * k) / 2, (200 - h * k) / 2, w * k, h * k);
    const { data } = c.getImageData(0, 0, 200, 200), add = Number($('bright').value), gray = new Float32Array(40000);
    for (let i = 0; i < 40000; i++) gray[i] = .299 * data[i * 4] + .587 * data[i * 4 + 1] + .114 * data[i * 4 + 2] + add;
    bits = toBlackWhite(gray, { dither: $('dither').checked });
  }
  $('imageLabel').textContent = picture ? 'Choose another image' : 'Choose an image';
  $('photoHint').textContent = picture ? 'Tap the preview to move the time.' : 'Without a new image, the watch keeps the one it has.';
  showFace();
}
$('image').onchange = async e => {
  const f = e.target.files[0]; if (!f) return;
  try { picture = await createImageBitmap(f); } catch { return notice('That image could not be opened', 'Try a JPG or PNG.', { bad: true }); }
  redraw(); edited();
  // A copy, because the phone may take back access to the original file.
  save('image', new Blob([await f.arrayBuffer()], { type: f.type })).catch(() => {});
};
['bright', 'dither', 'fit', 'style', 'color'].forEach(k => { $(k).oninput = () => { redraw(); edited(); }; });
$('view').onclick = e => {
  if (face !== PHOTO || !bits) return;
  const r = $('view').getBoundingClientRect(), at = (v, lo, hi) => Math.max(lo, Math.min(hi, Math.round(v)));
  timeX = at((e.clientX - r.left) / r.width * 200, 65, 135); timeY = at((e.clientY - r.top) / r.height * 200, 20, 180);
  showPreview(); edited();
};

// ---- Mission Clock ----
$('find').onclick = () => act('Looking up launches', async () => {
  const l = await nextLaunch();
  $('launchName').value = l.name.slice(0, 47); $('launchTime').value = local(l.date); details = l.details;
  showPreview(); saveDraft(); sent = false;
  notice('Launch found', 'Check it, then send.', { brief: true });
}, { failed: 'No launch found' });
// Details belong to the launch that was looked up, not to one typed by hand.
$('launchName').oninput = $('launchTime').oninput = () => { details = ''; showPreview(); edited(); };

// ---- drafts ----
const FIELDS = ['bright', 'style', 'color', 'launchName', 'launchTime'], SWITCHES = ['dither', 'fit'];
function saveDraft() {
  const d = { face, chosen, stars, timeX, timeY, details };
  FIELDS.forEach(k => { d[k] = $(k).value; }); SWITCHES.forEach(k => { d[k] = $(k).checked; });
  save('draft', d).catch(() => {});
}
async function restoreDraft() {
  const [d, image, known, starred] = await Promise.all(['draft', 'image', 'faces', 'stars'].map(load));
  watchStars = starred ?? null;
  if (known) faces = known;
  if (d) {
    ({ face, chosen, timeX, timeY, details } = d); stars = d.stars ?? null;
    FIELDS.forEach(k => { $(k).value = d[k]; }); SWITCHES.forEach(k => { $(k).checked = d[k]; });
  }
  if (image) picture = await createImageBitmap(image).catch(() => null);
}

// ---- versions ----
async function install(version, getBytes) {
  await act(`Downloading ${version}`, async () => {
    const bytes = await getBytes();
    await watch.send(KIND.FIRMWARE, bytes, p => {
      if (p === 1) leaving = true;  // the watch restarts as soon as it has checked the file
      showProgress(`Installing ${version}`, 'Keep the watch close.')(p);
    }).catch(e => { leaving = false; throw e; });
    leaving = true; ready = false; info = null;
    showVersions();
    notice('✓ Installed', `${version} is on the watch, which is restarting.`);
  }, { failed: 'Not installed' });
}
function showVersions() {
  const current = info && (info.version ?? '1.0.0'), newest = versions.find(v => !v.test);
  $('installed').textContent = current ? `On the watch: ${current}` : 'Connect to see which version is on the watch.';
  if (versions.length) $('versions').replaceChildren(...versions.map(v => {
    const box = document.createElement('section'), title = document.createElement('h3'), notes = document.createElement('p'), b = document.createElement('button');
    const on = current === v.version, tag = on ? 'on the watch' : v.test ? 'test' : v === newest ? 'newest' : '';
    box.className = 'panel version'; notes.className = 'notes'; b.className = 'plain';
    title.textContent = v.version;
    if (tag) { const t = document.createElement('span'); t.className = 'tag'; t.textContent = ` ${tag}`; title.append(t); }
    notes.textContent = `${v.date}\n${v.notes}`;
    b.textContent = on ? 'Install again' : 'Install'; b.setAttribute('aria-label', `${b.textContent} ${v.version}`);
    b.onclick = () => install(v.version, () => getFirmware(v, info));
    box.append(title, notes, b); return box;
  }));
  refresh();
}
$('fw').onchange = () => { $('fwLabel').textContent = $('fw').files[0]?.name ?? 'Choose firmware.bin'; refresh(); };
$('sendFw').onclick = () => install('your file', async () => {
  const bytes = new Uint8Array(await $('fw').files[0].arrayBuffer());
  checkFirmware(bytes, info);
  return bytes;
});
function route() {  // a real address, so the phone's Back button works
  const on = location.hash === '#versions', choosing = location.hash === '#faces', was = galleryOpen();
  $('versionsScreen').hidden = !on; $('gallery').hidden = !choosing; $('top').hidden = choosing;
  $('editor').hidden = on || choosing; $('deviceArrow').hidden = on;
  scrollTo(0, 0); refresh();
  if (choosing) { look = face; filter = 'All'; if (faces.length) showGallery(); if (tile(face)) bringUp(tile(face)); $('galleryTitle').focus({ preventScroll: true }); }
  else { opened = false; if (was) $('pick').focus({ preventScroll: true }); }
}
$('device').onclick = () => { location.hash = '#versions'; };
$('fontHint').onclick = () => { location.hash = '#versions'; setTimeout(() => $('fontState').scrollIntoView({ block: 'center' }), 50); };
$('back').onclick = () => { location.hash = ''; };
addEventListener('hashchange', route);

// ---- the font ----
// Its license does not allow publishing it, so it is picked once and stays on this phone.
let letters = null;
async function useFont(data) {
  const f = await new FontFace('Aeruno', data).load();
  if (letters) document.fonts.delete(letters);
  letters = f; document.fonts.add(f); showFont();
}
function showFont() {
  document.documentElement.classList.toggle('aeruno', !!letters);
  $('fontState').textContent = letters ? 'Your font is on this phone.' : 'Choose AERUNO-Trial.otf for the headings, names and buttons. It stays on this phone.';
  $('fontLabel').textContent = letters ? 'Choose another font' : 'Choose font file';
  $('fontRemove').hidden = !letters; $('fontHint').hidden = !!letters;
}
$('font').onchange = async e => {
  const f = e.target.files[0]; if (!f) return;
  const data = await f.arrayBuffer(); e.target.value = '';
  try { await useFont(data); } catch { return notice('That is not a font file', 'Choose the .otf file.', { bad: true }); }
  if (!working) notice('');
  try { await save('font', data); navigator.storage?.persist?.(); } catch { notice('Font not saved', 'It works until you close the app.', { bad: true }); }
};
$('fontRemove').onclick = async () => { document.fonts.delete(letters); letters = null; showFont(); await forget('font').catch(() => {}); };

// ---- start ----
showFont(); route();
load('font').then(data => data && useFont(data)).catch(() => {});
loadVersions().then(list => { versions = list; showVersions(); }, () => { $('versions').textContent = 'The version list could not be loaded.'; });
await Promise.all([loadFaces().catch(() => {}), restoreDraft()]);
if (!faces.length) faces = faceNames.length ? [...faceNames] : [PHOTO, MISSION];
if (!faces.includes(face)) face = faces[0];
redraw();
(function tick() { setTimeout(() => { showPreview(); if (galleryOpen()) showGallery(); tick(); }, 60000 - Date.now() % 60000); })();
document.addEventListener('visibilitychange', () => { if (!document.hidden) { showPreview(); if (galleryOpen()) showGallery(); } });
