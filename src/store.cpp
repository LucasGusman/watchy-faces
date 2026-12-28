#include "store.h"
#include "faces/faces.h"
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>

RTC_DATA_ATTR Config config;
static const char *PHOTO = "/photo.bin";
static const char *PHOTO_TMP = "/photo.tmp";

void loadConfig() {
  Preferences p;
  Config saved;
  config = Config{0, -300, 0, ""};
  p.begin("faces", false);
  if (p.getBytes("config", &saved, sizeof(saved)) == sizeof(saved)) config = saved;
  p.end();
  config.launchName[sizeof(config.launchName) - 1] = 0;
  if (config.face >= FACE_COUNT) config.face = 0;
}

void saveConfig() {
  Preferences p;
  p.begin("faces", false);
  p.putBytes("config", &config, sizeof(config));
  p.end();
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
