#include "faces.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <stdio.h>
#include "DSEG7_Classic_Bold_53.h"

void drawMinimal(Adafruit_GFX &g, const FaceData &d) {
  char text[32];
  g.fillScreen(paper(d));
  g.setTextColor(ink(d));

  g.setFont(&FreeSansBold12pt7b);
  centerText(g, DAYS[d.weekday], 100, 34);

  g.setFont(&DSEG7_Classic_Bold_53);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  g.setCursor(5, 113);
  g.print(text);

  g.setFont(&FreeSansBold12pt7b);
  snprintf(text, sizeof(text), "%d %s %d", d.day, MONTHS[d.month - 1], d.year);
  centerText(g, text, 100, 150);

  g.setFont(&FreeSans9pt7b);
  snprintf(text, sizeof(text), "%lu steps", (unsigned long)d.steps);
  g.setCursor(8, 188);
  g.print(text);
  drawBattery(g, 166, 177, d.batteryPercent, ink(d));
}
