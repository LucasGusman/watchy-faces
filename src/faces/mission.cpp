// Countdown to a launch time sent from the phone. Updates once a minute.
// Holding Down shows drawMissionDetails instead.
#include "faces.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <stdio.h>
#include <string.h>

static void box(Adafruit_GFX &g, const FaceData &d, int x, int value, const char *label) {
  char text[8];
  g.fillRoundRect(x, 78, 60, 54, 5, ink(d));
  g.setTextColor(paper(d));
  g.setFont(&FreeSansBold24pt7b);
  snprintf(text, sizeof(text), "%02d", value);
  centerText(g, text, x + 30, 122);
  g.setTextColor(ink(d));
  g.setFont(&FreeSans9pt7b);
  centerText(g, label, x + 30, 149);
}

void drawMission(Adafruit_GFX &g, const FaceData &d) {
  char text[40];
  g.fillScreen(paper(d));
  g.setTextColor(ink(d));

  g.setFont(&FreeSansBold12pt7b);
  snprintf(text, sizeof(text), "%02d:%02d", d.hour, d.minute);
  g.setCursor(6, 22);
  g.print(text);
  drawBattery(g, 168, 8, d.batteryPercent, ink(d));
  g.drawFastHLine(0, 30, SCREEN, ink(d));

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
  snprintf(text, sizeof(text), "%s", d.launchName);
  fitText(g, text, 190);
  centerText(g, text, 100, 49);
  centerText(g, before ? "T MINUS" : "T PLUS", 100, 70);

  box(g, d, 5, days, "days");
  box(g, d, 70, (minutes / 60) % 24, "hours");
  box(g, d, 135, minutes % 60, "min");

  int month, day, hour, minute;
  splitUtc(d.launchUtc + d.tzMinutes * 60, month, day, hour, minute);
  g.drawFastHLine(0, 162, SCREEN, ink(d));
  g.setFont(&FreeSansBold9pt7b);
  snprintf(text, sizeof(text), "%s %d  %02d:%02d local", MONTHS[month - 1], day,
           hour, minute);
  centerText(g, text, 100, 185);
}

void drawMissionDetails(Adafruit_GFX &g, const FaceData &d) {
  char text[48];
  g.fillScreen(paper(d));
  g.setTextColor(ink(d));
  g.setTextWrap(false);

  if (d.launchUtc == 0) {
    g.setFont(&FreeSansBold12pt7b);
    centerText(g, "No launch set", 100, 95);
    g.setFont(&FreeSans9pt7b);
    centerText(g, "Back twice to sync", 100, 125);
    return;
  }

  // The name gets two lines, split at the last space that fits.
  g.setFont(&FreeSansBold9pt7b);
  snprintf(text, sizeof(text), "%s", d.launchName);
  fitText(g, text, 190);
  size_t shown = strlen(text);
  if (d.launchName[shown]) {
    char *space = strrchr(text, ' ');
    if (space && d.launchName[shown] != ' ') {
      *space = 0;
      shown = space - text;
    }
    centerText(g, text, 100, 18);
    while (d.launchName[shown] == ' ') shown++;
    snprintf(text, sizeof(text), "%s", d.launchName + shown);
    fitText(g, text, 190);
    centerText(g, text, 100, 38);
  } else {
    centerText(g, text, 100, 28);
  }
  g.drawFastHLine(0, 47, SCREEN, ink(d));

  g.setFont(&FreeSans9pt7b);
  if (!d.launchDetails[0]) {
    centerText(g, "No details yet.", 100, 88);
    centerText(g, "Sync, then use Find", 100, 112);
    centerText(g, "next Florida launch.", 100, 134);
  } else {
    int y = 67;
    for (const char *line = d.launchDetails; *line;) {
      int n = strcspn(line, "\n");
      snprintf(text, sizeof(text), "%.*s", n, line);
      if (text[0] && y <= 155) {
        fitText(g, text, 194);
        g.setCursor(3, y);
        g.print(text);
        y += 22;
      }
      line += n;
      if (*line) line++;
    }
  }

  int month, day, hour, minute;
  splitUtc(d.launchUtc + d.tzMinutes * 60, month, day, hour, minute);
  g.drawFastHLine(0, 166, SCREEN, ink(d));
  g.setFont(&FreeSansBold9pt7b);
  snprintf(text, sizeof(text), "%s %d  %02d:%02d local", MONTHS[month - 1], day,
           hour, minute);
  centerText(g, text, 100, 188);
}
