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
void drawStarryHorizon(Adafruit_GFX &, const FaceData &) {}
void drawWordSearch(Adafruit_GFX &, const FaceData &) {}
void drawDeepRange(Adafruit_GFX &, const FaceData &) {}
void drawOctoBeat(Adafruit_GFX &, const FaceData &) {}
void drawBrushwork(Adafruit_GFX &, const FaceData &) {}
void drawSnailPost(Adafruit_GFX &, const FaceData &) {}
bool photoIsValid(const uint8_t *, int) { return false; }

struct ConfigV1 { uint8_t face; int16_t tzMinutes; uint32_t launchUtc; char launchName[48]; };  // firmware 1.0

static const int LAST = FACE_COUNT - 1;
static const uint32_t ALL = (1u << FACE_COUNT) - 1;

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

  // Favorites: all faces at first, then only the chosen ones, wrapping both ways
  Preferences().putBytes("config", &old, sizeof(old));
  flash.erase("favorites");
  loadConfig();
  CHECK(favoriteFaces() == ALL && nextFace(LAST, 1) == 0 && nextFace(0, -1) == LAST && nextFace(1, 1) == 2);
  CHECK(flash["favorites"].size() == 4);  // remembered at once, so later faces start unstarred
  CHECK(!setFavoriteFaces(0) && !setFavoriteFaces(1u << FACE_COUNT | 1) && favoriteFaces() == ALL);
  CHECK(setFavoriteFaces(0b10011));
  CHECK(nextFace(1, 1) == 4 && nextFace(4, 1) == 0 && nextFace(0, -1) == 4 && nextFace(4, -1) == 1);
  CHECK(nextFace(2, 1) == 4 && nextFace(2, -1) == 1 && nextFace(3, 1) == 4);  // from an unstarred face
  config.dark = 1;
  saveConfig();
  config = Config{};
  loadConfig();
  CHECK(favoriteFaces() == 0b10011 && config.dark);

  // 1.3 -> 1.2 -> 1.3: 1.2 accepts at most 168 bytes of "more", and writes only its own two keys
  CHECK(Preferences().getBytesLength("more") == 168);
  std::vector<uint8_t> more12(168);
  CHECK(Preferences().getBytes("more", more12.data(), 168) == 168 && more12[4] == 1);  // dark mode survives
  Preferences().putBytes("more", more12.data(), 168);
  loadConfig();
  CHECK(favoriteFaces() == 0b10011 && config.dark);

  CHECK(setFavoriteFaces(0b00100));  // only one
  CHECK(nextFace(2, 1) == 2 && nextFace(2, -1) == 2 && nextFace(0, 1) == 2);

  // 1.3 had five faces, all starred. The faces added since start unstarred.
  uint32_t five = 0b11111;
  Preferences().putBytes("favorites", &five, sizeof(five));
  loadConfig();
  CHECK(favoriteFaces() == 0b11111 && nextFace(4, 1) == 0 && nextFace(0, -1) == 4);

  // Installed over a version with more faces, where only a newer face was starred
  uint32_t newer = 1u << 17;
  Preferences().putBytes("favorites", &newer, sizeof(newer));
  loadConfig();
  CHECK(favoriteFaces() == ALL);
  saveConfig();
  CHECK(flash["favorites"][2] == 2);  // and the newer version gets its star back

  // A later version saved more than this one knows
  std::vector<uint8_t> tooBig(4000, 1);
  Preferences().putBytes("more", tooBig.data(), tooBig.size());
  loadConfig();
  CHECK(config.launchUtc == 1800000000 && !config.dark);
  printf("Settings tests passed\n");
}
