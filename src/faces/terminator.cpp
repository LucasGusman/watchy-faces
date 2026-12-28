// World map with day and night. Needs no internet: only the time.
// Day side: black land on white sea. Night side: inverted. The map looks the same
// in dark mode, because inverting it would swap day and night.
#include "faces.h"
#include "worldmap.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <math.h>
#include <stdio.h>

// Where the sun is directly overhead, in degrees. Accurate to about a degree,
// and one pixel on this map is 1.8 degrees.
static void subsolarPoint(uint32_t utc, float &lat, float &lon) {
  const float rad = M_PI / 180;
  // Days since 1 January 2000, 12:00 UTC (split up to keep float precision)
  int32_t s = (int32_t)(utc - 946728000UL);
  float days = s / 86400 + (s % 86400) / 86400.0f;
  float g = fmodf(357.529f + 0.98560028f * days, 360) * rad;
  float q = fmodf(280.459f + 0.98564736f * days, 360);
  float l = (q + 1.915f * sinf(g) + 0.020f * sinf(2 * g)) * rad;
  float e = 23.439f * rad;
  lat = asinf(sinf(e) * sinf(l)) / rad;
  float ra = atan2f(cosf(e) * sinf(l), cosf(l)) / rad;
  float eot = fmodf(q - ra + 540, 360);  // equation of time, in degrees
  if (eot < 0) eot += 360;
  eot -= 180;
  float hours = (utc % 86400) / 3600.0f;
  lon = fmodf(-15 * (hours - 12) - eot + 540, 360) - 180;
}

void drawTerminator(Adafruit_GFX &g, const FaceData &d) {
  const float rad = M_PI / 180;
  const int top = 50;
  char text[40];
  g.fillScreen(paper(d));

  float sunLat, sunLon;
  subsolarPoint(d.utc, sunLat, sunLon);
  float sinSun = sinf(sunLat * rad), cosSun = cosf(sunLat * rad);

  static float cosHour[200];
  for (int x = 0; x < 200; x++)
    cosHour[x] = cosf(((x + 0.5f) * 1.8f - 180 - sunLon) * rad);

  for (int y = 0; y < 100; y++) {
    float lat = (90 - (y + 0.5f) * 1.8f) * rad;
    float a = sinf(lat) * sinSun, b = cosf(lat) * cosSun;
    for (int x = 0; x < 200; x++) {
      bool land = pgm_read_byte(&WORLD_MAP[y * 25 + x / 8]) & (0x80 >> (x & 7));
      bool night = a + b * cosHour[x] < 0;
      g.drawPixel(x, top + y, land != night ? BLACK : WHITE);
    }
  }
  int sx = (sunLon + 180) / 1.8f, sy = top + (90 - sunLat) / 1.8f;
  g.fillCircle(sx, sy, 5, WHITE);
  g.drawCircle(sx, sy, 5, BLACK);
  g.fillCircle(sx, sy, 2, BLACK);
  g.drawFastHLine(0, top - 1, SCREEN, ink(d));
  g.drawFastHLine(0, top + 100, SCREEN, ink(d));

  g.setTextColor(ink(d));
  g.setFont(&FreeSansBold18pt7b);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  centerText(g, text, 100, 38);

  int month, day, hour, minute;
  splitUtc(d.utc, month, day, hour, minute);
  g.setFont(&FreeSans9pt7b);
  snprintf(text, sizeof(text), "%.3s %d %s", DAYS[d.weekday], d.day,
           MONTHS[d.month - 1]);
  g.setCursor(6, 180);
  g.print(text);
  snprintf(text, sizeof(text), "%02d:%02dZ", hour, minute);
  g.setCursor(136, 180);
  g.print(text);
}
