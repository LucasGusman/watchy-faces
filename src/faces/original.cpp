// The face the watch came with: "7_SEG" from the Watchy library 1.4.6, by
// SQFMI (MIT license, see original/LICENSE). Same fonts, icons and positions.
// Not carried over: live weather, which needs Wi-Fi, an account key and a
// location. The number is the watch's own temperature, marked by the chip icon
// that later Watchy versions use for it.
#include "faces.h"
#include <stdio.h>
#include "DSEG7_Classic_Bold_53.h"
#include "original/DSEG7_Classic_Bold_25.h"
#include "original/DSEG7_Classic_Regular_39.h"
#include "original/Seven_Segment10pt7b.h"
#include "original/icons.h"

// Prints so that the text ends at x = right.
static void rightText(Adafruit_GFX &g, const char *text, int right, int baselineY) {
  int16_t x, y;
  uint16_t w, h;
  g.getTextBounds(text, 0, baselineY, &x, &y, &w, &h);
  g.setCursor(right - w - x, baselineY);
  g.print(text);
}

void drawOriginal(Adafruit_GFX &g, const FaceData &d) {
  char text[16];
  g.fillScreen(paper(d));
  g.setTextColor(ink(d));
  g.setTextWrap(false);

  g.setFont(&DSEG7_Classic_Bold_53);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  g.setCursor(5, 58);
  g.print(text);

  g.setFont(&Seven_Segment10pt7b);
  rightText(g, DAYS[d.weekday], d.weekday == 3 ? 90 : 85, 85);  // Wednesday is too long, as in the original
  rightText(g, MONTHS[d.month - 1], 85, 110);

  g.setFont(&DSEG7_Classic_Bold_25);
  snprintf(text, sizeof(text), "%02d", d.day);
  g.setCursor(5, 120);
  g.print(text);
  snprintf(text, sizeof(text), "%d", d.year);
  g.setCursor(5, 150);
  g.print(text);

  g.drawBitmap(10, 165, ICON_STEPS, 19, 23, ink(d));
  snprintf(text, sizeof(text), "%lu", (unsigned long)d.steps);
  g.setCursor(35, 190);
  g.print(text);

  g.drawBitmap(120, 77, d.wifi ? ICON_WIFI : ICON_WIFIOFF, 26, 18, ink(d));

  // Three bars, at about the voltages the Watchy library uses.
  int bars = d.batteryPercent > 77 ? 3 : d.batteryPercent > 33 ? 2 : d.batteryPercent > 0 ? 1 : 0;
  g.drawBitmap(154, 73, ICON_BATTERY, 37, 21, ink(d));
  for (int i = 0; i < bars; i++) g.fillRect(159 + i * 9, 78, 7, 11, ink(d));

  // Three digits do not fit in the large font next to the year.
  bool wide = d.temperatureF > 99 || d.temperatureF < -9;
  g.setFont(wide ? &DSEG7_Classic_Bold_25 : &DSEG7_Classic_Regular_39);
  snprintf(text, sizeof(text), "%d", d.temperatureF);
  rightText(g, text, 159, wide ? 136 : 150);
  g.drawBitmap(165, 110, ICON_FAHRENHEIT, 26, 20, ink(d));
  g.drawBitmap(145, 158, ICON_CHIP, 48, 32, ink(d));
}
