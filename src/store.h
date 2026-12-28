#pragma once
// What the watch remembers. Kept in memory that survives deep sleep, with a
// copy in flash that also survives a flat battery.
#include <stdint.h>

struct Config {
  uint8_t face;
  int16_t tzMinutes;
  uint32_t launchUtc;
  char launchName[48];
  // ---- Added in 1.1. Saved separately, so 1.0 can still read the part above.
  uint32_t detailsFor;      // the launch time these details belong to
  uint8_t dark;
  char launchDetails[161];  // see FaceData
  // ---- Add new fields here, at the end.
};
extern Config config;

void loadConfig();
void saveConfig();
const char *launchDetails();  // "" if there are none for the current launch
bool loadPhoto(uint8_t *out);         // false if there is no valid image
bool savePhoto(const uint8_t *data);  // writes a temp file, then swaps it in
