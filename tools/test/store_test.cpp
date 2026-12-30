// Saved settings must survive updates in both directions. Runs the real store.cpp.
#include "../../src/faces/faces.h"
#include "../../src/store.h"
#include <Preferences.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

// store.cpp only counts the faces, so empty ones will do.
void drawMinimal(Adafruit_GFX &, const FaceData &) {}
void drawMission(Adafruit_GFX &, const FaceData &) {}
void drawTerminator(Adafruit_GFX &, const FaceData &) {}
void drawPhoto(Adafruit_GFX &, const FaceData &) {}
void drawStarfield(Adafruit_GFX &, const FaceData &) {}
bool photoIsValid(const uint8_t *, int) { return false; }

struct ConfigV1 { uint8_t face; int16_t tzMinutes; uint32_t launchUtc; char launchName[48]; };  // firmware 1.0

int main() {
  loadConfig();  // brand new watch
  CHECK(config.face == 0 && config.tzMinutes == -300 && config.launchUtc == 0 && !config.dark && !launchDetails()[0]);

  // 1.0 -> 1.1
  ConfigV1 old{3, -240, 1800000000, "Starliner-1"};
  Preferences().putBytes("config", &old, sizeof(old));
  loadConfig();
  CHECK(config.face == 3 && config.tzMinutes == -240 && config.launchUtc == 1800000000);
  CHECK(!strcmp(config.launchName, "Starliner-1") && !config.dark && !launchDetails()[0]);

  // Everything new is kept
  config.dark = 1;
  config.detailsFor = config.launchUtc;
  strcpy(config.launchDetails, "Atlas V");
  saveConfig();
  config = Config{};
  loadConfig();
  CHECK(config.dark && config.face == 3 && !strcmp(launchDetails(), "Atlas V"));

  // 1.1 -> 1.0: the old firmware asks for exactly its own size
  ConfigV1 back{};
  CHECK(Preferences().getBytes("config", &back, sizeof(back)) == sizeof(back));
  CHECK(back.face == 3 && back.launchUtc == 1800000000 && !strcmp(back.launchName, "Starliner-1"));

  // 1.0 sets another launch, then 1.1 again: old details must not show
  back.launchUtc = 1900000000;
  Preferences().putBytes("config", &back, sizeof(back));
  loadConfig();
  CHECK(config.dark && config.launchUtc == 1900000000 && !launchDetails()[0]);

  // A later version saved more than this one knows
  std::vector<uint8_t> tooBig(4000, 1);
  Preferences().putBytes("more", tooBig.data(), tooBig.size());
  loadConfig();
  CHECK(config.launchUtc == 1900000000 && !config.dark);
  printf("Settings tests passed\n");
}
