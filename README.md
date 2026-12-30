# Watchy starter

Eleven watch faces, plus phone sync over Bluetooth. For Watchy v2.0 (default) and v1.5. Full guide: https://claude.ai/artifact/UwWm27Hi3uPNqRF9Gkmrvf

**Status:** v1.1 runs on a real v2.0 watch. Checked there: buttons and holds, dark mode, launch details, clock, battery reading, phone sync from Android, installing from the version list, and going back to 1.0.0 and forward again with settings kept. Not checked: interrupted updates, battery life, and the v1.5 build on a watch. Use a USB-A to USB-C data cable; C-to-C did not work.

| Light | Dark |
|---|---|
| ![Faces in light mode](docs/faces-light.png) | ![Faces in dark mode](docs/faces-dark.png) |

The last column is the launch details screen. The rows are test cases, including names that are too long on purpose.

## Commands (PowerShell, in this folder)

| Do this | Command |
|---|---|
| Find the watch's port | `.venv\Scripts\pio device list` |
| Back up the original firmware | `.venv\Scripts\python tools\backup.py COM7` |
| Build | `.venv\Scripts\pio run` |
| Build and flash | `.venv\Scripts\pio run -t upload --upload-port COM7` |
| Same, for v1.5 | add `-e watchy_v15` |
| Preview all faces | `.venv\Scripts\python tools\preview\preview.py` |
| Test the phone page | `node app\test.mjs` |
| Update the page's face previews | `.venv\Scripts\python tools\web\build.py` |
| Check those previews | `node tools\web\faces_test.mjs` |
| Try every page feature with a pretend watch | `node tools\web\page_test.mjs` (needs Playwright) |
| Test the saved settings | `.venv\Scripts\python tools\test\run.py` |
| Serve the phone page | `.venv\Scripts\python -m http.server 8765 --bind 127.0.0.1 --directory app` |

To put the original firmware back:

`.venv\Scripts\python -m esptool --port COM7 write-flash 0 backup\<your file>.bin`

`COM7` is an example. Use the port whose description mentions USB (for example CP210x or CH340), not "Serial over Bluetooth".

## Buttons

| On a face | Press | Hold until it buzzes |
|---|---|---|
| Up | Previous starred face | Dark or light mode, all faces |
| Down | Next starred face | Launch details (Mission Clock), or play the animation (animated faces) |
| Back | Phone sync | Same as a press |
| Menu | Standard menu | Same as a press |

Star faces in the phone app's gallery. Until you change the stars, every face is starred; faces added by a later version start unstarred. A face without a star can still be sent from the phone.

Octo Beat is animated. It plays for about four seconds when you switch to it with Up or Down, or hold Down, then stands still to save the battery. Back still opens phone sync while it plays.

Any button closes the launch details. They also close by themselves within two minutes.

## Phone page

![The phone page](docs/app.png)

Cyber WorkBench: pick a face in the gallery, change its settings, then tap Send to Watchy. Nothing is sent before that. Drafts stay on the phone. Tap **Watchy** at the top for versions and the font.

<img src="docs/gallery.png" width="300" alt="The gallery: three faces per row, with the tapped face larger at the bottom">

In the gallery, tapping a face shows it larger, with its star. **Use this face** chooses it. Animated faces move there.

The headings use the AERUNO font. Its license does not allow publishing it, so it is not in this repo: pick the font file once in the app and it stays on that phone. Only the sign is included, as artwork.

## Add a face

1. Copy `src/faces/minimal.cpp` and rename its function.
2. In `src/faces/faces.h`, declare it and add it to `FACES`. Draw with `ink(d)` and `paper(d)` so dark mode works.
3. For an animated face, add the number of pictures in its loop after the function in `FACES`, and draw picture `d.frame`, counted from 0. The phone page then moves its preview.
4. Preview, run `tools\web\build.py` so the phone page can show it, then build. Send `.pio/build/watchy_v20/firmware.bin` from the phone page, or flash over USB.

## Where things are

- `src/faces/` faces, no watch-specific code
- `src/sync/` Bluetooth, see `PROTOCOL.md`
- `src/store.*` saved settings and picture
- `app/` phone page, live at https://lucasgusman.github.io/watchy-faces/
- `tools/web/` builds the face previews for the phone page, and its browser test
- `tools/` preview, tests, backup, map generator, version pins
- `docs/IDEAS.md` what could come next

## Versions

Each version is a Git tag. Pushing a tag builds the firmware, creates a [release](https://github.com/LucasGusman/watchy-faces/releases) and republishes the phone page. Tags like `v1.1.0-beta.1` are test versions. `v1.0.0` is the first version that ran on the watch.

Starfield face: artwork from [watchy-starfield](https://github.com/Prokuon/watchy-starfield) by Prokuon, MIT license. Starry Horizon face: stars and grid from [watchy-faces](https://github.com/dandelany/watchy-faces) by Dan Delany, MIT license; its digits come from a font by TypeTogether, SIL Open Font License. World map: Natural Earth (public domain). Launch data: The Space Devs.
