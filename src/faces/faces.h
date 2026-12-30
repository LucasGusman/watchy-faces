#pragma once
// Every face is one function that draws on a 200x200 black/white canvas.
// Faces only use Adafruit_GFX, never Watchy itself, so the same file also
// runs on your PC (see tools/preview).
#include <Adafruit_GFX.h>
#include <stdint.h>

static const uint16_t BLACK = 0x0000;
static const uint16_t WHITE = 0xFFFF;
static const int SCREEN = 200;

// Image sent from the phone: 8-byte header, then 200x200 pixels, 1 bit each.
// Most significant bit first, 1 = white, 25 bytes per row.
static const int PHOTO_HEADER = 8;
static const int PHOTO_PIXELS = 5000;
static const int PHOTO_SIZE = PHOTO_HEADER + PHOTO_PIXELS;
// Header: 'W' 'F' version timeStyle(0 none, 1 small, 2 large) centerX centerY
//         textColor(0 black, 1 white) reserved
bool photoIsValid(const uint8_t *p, int size);

struct FaceData {
  int year, month, day;     // local date, month 1-12
  int weekday;              // 0 = Sunday
  int hour, minute;         // local time, 24 h
  uint32_t utc;             // seconds since 1970, UTC
  int batteryPercent;
  uint32_t steps;
  uint32_t launchUtc;       // 0 = none set
  const char *launchName;
  int tzMinutes;            // local time minus UTC
  const uint8_t *photo;     // PHOTO_SIZE bytes, or nullptr
  bool dark;                // hold Up to switch
  const char *launchDetails;  // rocket, company, pad, mission, status: one per line. "" = none
  bool wifi;                // Wi-Fi is set up on the watch
  int frame;                // animated faces: which picture to draw, from 0. Always 0 when standing still
};

// Draw with these two instead of BLACK and WHITE, and dark mode just works.
inline uint16_t ink(const FaceData &d) { return d.dark ? WHITE : BLACK; }
inline uint16_t paper(const FaceData &d) { return d.dark ? BLACK : WHITE; }

typedef void (*FaceFn)(Adafruit_GFX &g, const FaceData &d);
// frames: leave it out for a still face. An animated face says how many pictures its loop has.
struct Face { const char *name; FaceFn draw; int frames; };

void drawMinimal(Adafruit_GFX &g, const FaceData &d);
void drawMission(Adafruit_GFX &g, const FaceData &d);
void drawMissionDetails(Adafruit_GFX &g, const FaceData &d);  // hold Down on Mission Clock
void drawTerminator(Adafruit_GFX &g, const FaceData &d);
void drawPhoto(Adafruit_GFX &g, const FaceData &d);
void drawStarfield(Adafruit_GFX &g, const FaceData &d);
void drawStarryHorizon(Adafruit_GFX &g, const FaceData &d);
void drawWordSearch(Adafruit_GFX &g, const FaceData &d);
void drawDeepRange(Adafruit_GFX &g, const FaceData &d);
void drawOctoBeat(Adafruit_GFX &g, const FaceData &d);
void drawBrushwork(Adafruit_GFX &g, const FaceData &d);
void drawSnailPost(Adafruit_GFX &g, const FaceData &d);

// Add your own face here: declare it above, list it below. Add at the end,
// because the watch remembers the chosen face by its number.
static const Face FACES[] = {
    {"Minimal", drawMinimal},
    {"Mission Clock", drawMission},
    {"Earth Terminator", drawTerminator},
    {"Phone Face", drawPhoto},
    {"Starfield", drawStarfield},
    {"Starry Horizon", drawStarryHorizon},
    {"Word Search", drawWordSearch},
    {"Deep Range", drawDeepRange},
    {"Octo Beat", drawOctoBeat, 4},
    {"Brushwork", drawBrushwork},
    {"Snail Post", drawSnailPost},
};
static const int FACE_COUNT = sizeof(FACES) / sizeof(FACES[0]);

// Helpers (common.cpp)
extern const char *const DAYS[7];
extern const char *const MONTHS[12];
void centerText(Adafruit_GFX &g, const char *text, int centerX, int baselineY);
void fitText(Adafruit_GFX &g, char *text, int width);  // cuts the end off until it fits
void drawBattery(Adafruit_GFX &g, int x, int y, int percent, uint16_t color);
void splitUtc(uint32_t t, int &month, int &day, int &hour, int &minute);
