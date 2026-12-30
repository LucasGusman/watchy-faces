// The watch's own faces, built for the phone page, so previews match the watch.
// Built by tools/web/build.py. The page side is app/faces.js.
#include "../../src/faces/faces.h"
#include <string.h>

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static GFXcanvas1 canvas(SCREEN, SCREEN);
static uint8_t photo[PHOTO_SIZE];
static char launchName[48];

EXPORT(face_count) int faceCount() { return FACE_COUNT; }
EXPORT(face_name) const char *faceName(int i) { return FACES[i].name; }
EXPORT(face_frames) int faceFrames(int i) { return FACES[i].frames > 1 ? FACES[i].frames : 1; }
EXPORT(photo_buffer) uint8_t *photoBuffer() { return photo; }
EXPORT(launch_name_buffer) char *launchNameBuffer() { return launchName; }

// Returns 5,000 bytes, 1 bit per pixel, 1 = white.
EXPORT(draw_face)
const uint8_t *drawFace(int face, uint32_t utc, int tzMinutes, int year, int month, int day, int weekday, int hour,
                        int minute, int battery, uint32_t steps, uint32_t launchUtc, int hasPhoto, int dark, int wifi,
                        int frame) {
  FaceData d = {};
  d.year = year;
  d.month = month;
  d.day = day;
  d.weekday = weekday;
  d.hour = hour;
  d.minute = minute;
  d.utc = utc;
  d.batteryPercent = battery;
  d.steps = steps;
  d.launchUtc = launchUtc;
  d.launchName = launchName;
  d.tzMinutes = tzMinutes;
  d.photo = hasPhoto ? photo : nullptr;
  d.dark = dark;
  d.launchDetails = "";
  d.wifi = wifi;
  d.frame = frame;
  if (face >= 0 && face < FACE_COUNT) FACES[face].draw(canvas, d);
  return canvas.getBuffer();
}
