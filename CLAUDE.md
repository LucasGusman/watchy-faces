# Watchy faces

Firmware for one Watchy v2.0 smartwatch (ESP32, 200x200 black/white e-paper) and the web page that syncs it over Bluetooth. `README.md` has the layout and commands.

## How to work here

- One branch per change, then a pull request with preview images. Never commit straight to `main`. Merge only when the owner says the version works on the watch.
- Test version: push an annotated tag such as `v1.2.0-beta.1` on the branch. Release: tag `v1.2.0` on `main` after merging. The tag message is shown to the owner on the phone page, so write it plainly.
- **This repo is public.** Never commit the AERUNO font file; its license forbids publishing it. Never commit passwords, API keys, a home location or `backup/` (it can hold the Wi-Fi password).
- Ask before flashing over USB.

## Rules that keep the watch updatable

- A plain **Back** press on a face must always open phone sync. Without it, the next update needs a USB cable.
- Keep `min_spiffs.csv`: it has the second app slot wireless updates need.
- New fields go at the **end** of `Config` (`src/store.h`). Settings must survive installing a newer or an older version; `tools/test/run.py` checks this.
- The page must keep working with older firmware, because it is what installs newer versions.
- Faces in `src/faces/` use only Adafruit_GFX, so they can be previewed on a PC. Look at the preview images after every face change.

## Checks

`node app/test.mjs`, `pio run`, `python tools/test/run.py`, then `python tools/preview/preview.py`. For the page: `node tools/web/faces_test.mjs` and `node tools/web/page_test.mjs`. After a face change, run `python tools/web/build.py` and copy the two sheets from `tools/preview/out/` to `docs/`.
