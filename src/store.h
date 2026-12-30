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
  // ---- Added in 1.3. Saved on its own, because 1.1 and 1.2 drop everything
  // in the part above if that part grows.
  uint32_t favorites;       // starred faces: bit 0 = face 0. Up and Down use only these
  // ---- Add new fields here, at the end, and save each group on its own too.
};
extern Config config;

void loadConfig();
void saveConfig();
uint32_t favoriteFaces();              // the starred faces this firmware has, never none
bool setFavoriteFaces(uint32_t faces);  // false if none, or if one does not exist. Does not save
int nextFace(int from, int step);      // the next starred face. step: 1 or -1
const char *launchDetails();  // "" if there are none for the current launch
bool loadPhoto(uint8_t *out);         // false if there is no valid image
bool savePhoto(const uint8_t *data);  // writes a temp file, then swaps it in
