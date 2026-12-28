// Countdown to a launch time sent from the phone. Updates once a minute.
#include "faces.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <stdio.h>

static void box(Adafruit_GFX &g, int x, int value, const char *label) {
  char text[8];
  g.fillRoundRect(x, 78, 60, 54, 5, WHITE);
  g.setTextColor(BLACK);
  g.setFont(&FreeSansBold24pt7b);
  snprintf(text, sizeof(text), "%02d", value);
  centerText(g, text, x + 30, 122);
  g.setTextColor(WHITE);
  g.setFont(&FreeSans9pt7b);
  centerText(g, label, x + 30, 149);
}

void drawMission(Adafruit_GFX &g, const FaceData &d) {
  char text[40];
  g.fillScreen(BLACK);
  g.setTextColor(WHITE);

  g.setFont(&FreeSansBold12pt7b);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  g.setCursor(6, 22);
  g.print(text);
  drawBattery(g, 168, 8, d.batteryPercent, WHITE);
  g.drawFastHLine(0, 30, SCREEN, WHITE);

  if (d.launchUtc == 0) {
    g.setFont(&FreeSansBold12pt7b);
    centerText(g, "No launch set", 100, 95);
    g.setFont(&FreeSans9pt7b);
    centerText(g, "Press Back to sync", 100, 125);
    return;
  }

  // Before launch, round up so T-0 appears in the minute of liftoff.
  bool before = d.launchUtc > d.utc;
  uint32_t seconds = before ? d.launchUtc - d.utc : d.utc - d.launchUtc;
  uint32_t minutes = before ? (seconds + 59) / 60 : seconds / 60;
  int days = minutes / 1440;
  if (days > 99) days = 99;

  // The name is cut to fit one line.
  g.setFont(&FreeSansBold9pt7b);
  g.setTextWrap(false);
  snprintf(text, sizeof(text), "%s", d.launchName);
  for (int n = strlen(text); n > 0; n--) {
    int16_t x, y;
    uint16_t w, h;
    text[n] = 0;
    g.getTextBounds(text, 0, 50, &x, &y, &w, &h);
    if (w <= 190) break;
  }
  centerText(g, text, 100, 49);
  centerText(g, before ? "T MINUS" : "T PLUS", 100, 70);

  box(g, 5, days, "days");
  box(g, 70, (minutes / 60) % 24, "hours");
  box(g, 135, minutes % 60, "min");

  int month, day, hour, minute;
  splitUtc(d.launchUtc + d.tzMinutes * 60, month, day, hour, minute);
  g.drawFastHLine(0, 162, SCREEN, WHITE);
  g.setFont(&FreeSansBold9pt7b);
  snprintf(text, sizeof(text), "%s %d  %02d:%02d local", MONTHS[month - 1], day,
           hour, minute);
  centerText(g, text, 100, 185);
}
