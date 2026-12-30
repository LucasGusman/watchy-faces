// Keeps drafts and the font on this phone, in the browser's own storage. Nothing here is sent anywhere.
const open = new Promise((resolve, reject) => {
  const r = indexedDB.open('workbench', 1);
  r.onupgradeneeded = () => r.result.createObjectStore('saved');
  r.onsuccess = () => resolve(r.result);
  r.onerror = () => reject(r.error);
});
open.catch(() => {});  // private windows may refuse; the page then works without saving

async function run(mode, job) {
  const db = await open;
  return new Promise((resolve, reject) => {
    const t = db.transaction('saved', mode), r = job(t.objectStore('saved'));
    t.oncomplete = () => resolve(r.result);
    t.onerror = t.onabort = () => reject(t.error);
  });
}
export const load = key => run('readonly', s => s.get(key)).catch(() => undefined);
export const save = (key, value) => run('readwrite', s => s.put(value, key));
export const forget = key => run('readwrite', s => s.delete(key));
