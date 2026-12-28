#include "store.h"
#include "faces/faces.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <stddef.h>

RTC_DATA_ATTR Config config;
static const char *PHOTO = "/photo.bin";
static const char *PHOTO_TMP = "/photo.tmp";

// "config" is the part firmware 1.0 knows; "more" is everything added since.
// Each version can read what the others saved, in both directions.
static const size_t BASE = offsetof(Config, detailsFor);
static_assert(BASE == 56, "firmware 1.0 saved exactly 56 bytes");
static uint8_t *more() { return (uint8_t *)&config + BASE; }

void loadConfig() {
  Preferences p;
  config = Config{};
  config.tzMinutes = -300;
  p.begin("faces", false);
  if (p.getBytesLength("config") == BASE) p.getBytes("config", &config, BASE);
  size_t n = p.getBytesLength("more");
  if (n > 0 && n <= sizeof(Config) - BASE) p.getBytes("more", more(), n);
  p.end();
  config.launchName[sizeof(config.launchName) - 1] = 0;
  config.launchDetails[sizeof(config.launchDetails) - 1] = 0;
  if (config.face >= FACE_COUNT) config.face = 0;
}

void saveConfig() {
  Preferences p;
  p.begin("faces", false);
  p.putBytes("config", &config, BASE);
  p.putBytes("more", more(), sizeof(Config) - BASE);
  p.end();
}

const char *launchDetails() {
  return config.launchUtc && config.detailsFor == config.launchUtc ? config.launchDetails : "";
}

bool loadPhoto(uint8_t *out) {
  if (!LittleFS.begin(false)) return false;
  File f = LittleFS.open(PHOTO, "r");
  int n = f ? f.read(out, PHOTO_SIZE) : 0;
  bool ok = f && (int)f.size() == PHOTO_SIZE && photoIsValid(out, n);
  if (f) f.close();
  LittleFS.end();
  return ok;
}

bool savePhoto(const uint8_t *data) {
  if (!LittleFS.begin(true)) return false;  // true: format on first use
  File f = LittleFS.open(PHOTO_TMP, "w");
  bool ok = f && f.write(data, PHOTO_SIZE) == PHOTO_SIZE;
  if (f) f.close();
  if (ok) ok = LittleFS.rename(PHOTO_TMP, PHOTO);
  LittleFS.end();
  return ok;
}
