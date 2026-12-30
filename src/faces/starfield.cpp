// "Starfield" by Prokuon (MIT license, see starfield/LICENSE), redrawn with the
// same artwork and positions. Dawn and dusk are estimates: they come from the
// time zone and a middle latitude, because no location is stored on the watch.
#include "faces.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "starfield/Seven_Segment10pt7b.h"
#include "starfield/art.h"

static const double RAD = 3.14159265358979 / 180;
static const double LATITUDE = 31;  // the original face's own setting

// Degrees the moon is ahead of the sun: 0 new, 90 first quarter, 180 full.
static double moonAngle(uint32_t utc) {
  double t = (utc / 86400.0 - 10957.5) / 36525;  // centuries since 2000
  double d = fmod(297.8502 + 445267.1115 * t, 360);
  double sun = fmod(357.5291 + 35999.0503 * t, 360) * RAD;
  double moon = fmod(134.9634 + 477198.8676 * t, 360) * RAD;
  double a = d + 6.289 * sin(moon) - 2.1 * sin(sun) + 1.274 * sin(2 * d * RAD - moon) +
             0.658 * sin(2 * d * RAD) + 0.214 * sin(2 * moon) + 0.11 * sin(d * RAD);
  return fmod(fmod(a, 360) + 360, 360);
}

static int moonPicture(double angle) {  // 0 new, 6 full; 1-5 shrinking, 7-11 growing
  double lit = (1 - cos(angle * RAD)) / 2;
  int step = lit < 0.1 ? 0 : lit < 0.25 ? 1 : lit < 0.4 ? 2 : lit < 0.6 ? 3 : lit < 0.75 ? 4 : lit < 0.9 ? 5 : 6;
  return angle <= 180 && step > 0 ? 12 - step : step;
}

// Half the length of the day in minutes. Noon is taken as 12:00.
static int halfDay(int month, int day) {
  double declination = -23.44 * cos((30.4 * (month - 1) + day + 10) / 365 * 360 * RAD) * RAD;
  double lat = LATITUDE * RAD;
  // -0.833: the sun's edge, seen through the air, at the horizon
  double c = (sin(-0.833 * RAD) - sin(lat) * sin(declination)) / (cos(lat) * cos(declination));
  return (int)(acos(c) / RAD * 4);
}

template <size_t N>
static void digits(Adafruit_GFX &g, const FaceData &d, const unsigned char (&art)[10][N], long value,
                   int count, int x, int y, int step, int w, int h) {
  for (int i = count - 1; i >= 0; i--, value /= 10)
    g.drawBitmap(x + i * step, y, art[value % 10], w, h, ink(d));
}

static void rightText(Adafruit_GFX &g, const char *text, int right, int baselineY) {
  int16_t x, y;
  uint16_t w, h;
  g.getTextBounds(text, 0, baselineY, &x, &y, &w, &h);
  g.setCursor(right - w, baselineY);
  g.print(text);
}

void drawStarfield(Adafruit_GFX &g, const FaceData &d) {
  g.fillScreen(paper(d));
  g.setTextColor(ink(d));
  g.setTextWrap(false);
  g.drawBitmap(0, 0, FIELD, 200, 200, ink(d));

  digits(g, d, BIG, d.hour, 2, 11, 5, 44, 33, 53);
  digits(g, d, BIG, d.minute, 2, 111, 5, 44, 33, 53);

  char text[12];
  g.setFont(&Seven_Segment10pt7b);
  snprintf(text, sizeof(text), "%.*s", (int)strlen(DAYS[d.weekday]) - 3, DAYS[d.weekday]);  // no "day"
  rightText(g, text, d.weekday == 3 ? 81 : 76, 86);
  rightText(g, MONTHS[d.month - 1], 79, 110);
  digits(g, d, MEDIUM, d.day, 2, 8, 95, 21, 16, 25);
  digits(g, d, MEDIUM, d.year, 4, 8, 129, 21, 16, 25);

  // Steps, and a bar that is full at 10,000.
  long steps = d.steps > 99999 ? 99999 : d.steps;
  digits(g, d, MEDIUM, steps, 5, 8, 165, 21, 16, 25);
  g.fillRect(131, 148, steps >= 10000 ? 61 : 61 * steps / 10000, 9, ink(d));

  g.drawBitmap(118, 168, d.wifi ? WIFI_ON : WIFI_OFF_ICON, 25, 18, ink(d));
  g.fillRect(155, 169, 37 * d.batteryPercent / 100, 15, ink(d));
  g.drawBitmap(131, 74, MOON[moonPicture(moonAngle(d.utc))], 61, 61, ink(d));

  // The arrow climbs from dawn to dusk.
  int half = halfDay(d.month, d.day), dawn = 720 - half, dusk = 720 + half;
  int now = d.hour * 60 + d.minute;
  int climb = now <= dawn ? 0 : now >= dusk ? 60 : (now - dawn) * 60 / (dusk - dawn);
  g.drawBitmap(110, 132 - climb, ARROW, 3, 5, ink(d));
  digits(g, d, TINY, dusk / 60, 2, 116, 67, 4, 3, 5);
  digits(g, d, TINY, dusk % 60, 2, 128, 67, 4, 3, 5);
  digits(g, d, TINY, dawn / 60, 2, 116, 137, 4, 3, 5);
  digits(g, d, TINY, dawn % 60, 2, 128, 137, 4, 3, 5);
}
