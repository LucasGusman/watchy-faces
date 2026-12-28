#pragma once
// What the watch remembers. Kept in memory that survives deep sleep, with a
// copy in flash that also survives a flat battery.
#include <stdint.h>

struct Config {
  uint8_t face;
  int16_t tzMinutes;
  uint32_t launchUtc;
  char launchName[48];
};
extern Config config;

void loadConfig();
void saveConfig();
bool loadPhoto(uint8_t *out);         // false if there is no valid image
bool savePhoto(const uint8_t *data);  // writes a temp file, then swaps it in
